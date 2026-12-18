#include "Globals.h"
#include "ModuleResources.h"
#include "ModuleD3D12.h"

#include "DirectXTex.h"

ModuleResources::ModuleResources(ModuleD3D12* d3d12) : d3d12(d3d12)
{
    assert(d3d12);
}

bool ModuleResources::init()
{
    ID3D12Device5* device = d3d12->getDevice();

    if (FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocator))))
    {
        LOG_ERROR("Failed to create resources command allocator");
        return false;
    }

    if (FAILED(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, commandAllocator.Get(), nullptr, IID_PPV_ARGS(&commandList))))
    {
        LOG_ERROR("Failed to create resources command list");
        return false;
    }

    // Lists are created open; close it so the first Reset() is valid
    commandList->Close();
    return true;
}

bool ModuleResources::cleanUp()
{
    commandList.Reset();
    commandAllocator.Reset();
    return true;
}

ComPtr<ID3D12Resource> ModuleResources::createUploadBuffer(const void* data, size_t size)
{
    assert(size > 0);

    D3D12_HEAP_PROPERTIES heapProps = {};
    heapProps.Type = D3D12_HEAP_TYPE_UPLOAD;

    D3D12_RESOURCE_DESC desc = {};
    desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    desc.Width = size;
    desc.Height = 1;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = 1;
    desc.Format = DXGI_FORMAT_UNKNOWN;
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

    ComPtr<ID3D12Resource> buffer;
    if (FAILED(d3d12->getDevice()->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc,
        D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&buffer))))
    {
        LOG_ERROR("Failed to create upload buffer");
        return nullptr;
    }

    if (data)
    {
        // Empty read range: the CPU won't read from this buffer
        D3D12_RANGE readRange = { 0, 0 };
        void* mapped = nullptr;
        if (FAILED(buffer->Map(0, &readRange, &mapped)))
        {
            LOG_ERROR("Failed to map upload buffer");
            return nullptr;
        }

        memcpy(mapped, data, size);
        buffer->Unmap(0, nullptr);
    }

    return buffer;
}

ComPtr<ID3D12Resource> ModuleResources::createDefaultBuffer(const void* data, size_t size, D3D12_RESOURCE_STATES finalState)
{
    assert(commandList && "createDefaultBuffer() before init()");
    assert(size > 0);

    D3D12_HEAP_PROPERTIES heapProps = {};
    heapProps.Type = D3D12_HEAP_TYPE_DEFAULT;

    D3D12_RESOURCE_DESC desc = {};
    desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    desc.Width = size;
    desc.Height = 1;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = 1;
    desc.Format = DXGI_FORMAT_UNKNOWN;
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

    ComPtr<ID3D12Resource> buffer;
    if (FAILED(d3d12->getDevice()->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc,
        D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&buffer))))
    {
        LOG_ERROR("Failed to create default buffer");
        return nullptr;
    }

    ComPtr<ID3D12Resource> upload = createUploadBuffer(data, size);
    if (!upload)
        return nullptr;

    // The previous copy was flushed, so the allocator is no longer in use by the GPU
    commandAllocator->Reset();
    commandList->Reset(commandAllocator.Get(), nullptr);

    commandList->CopyBufferRegion(buffer.Get(), 0, upload.Get(), 0, size);

    if (finalState != D3D12_RESOURCE_STATE_COMMON)
    {
        D3D12_RESOURCE_BARRIER barrier = {};
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Transition.pResource = buffer.Get();
        barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
        barrier.Transition.StateAfter = finalState;
        commandList->ResourceBarrier(1, &barrier);
    }

    commandList->Close();

    ID3D12CommandList* lists[] = { commandList.Get() };
    d3d12->getCommandQueue()->ExecuteCommandLists(1, lists);

    // The upload buffer must stay alive until the copy has finished
    d3d12->flush();

    return buffer;
}

ComPtr<ID3D12Resource> ModuleResources::createTextureFromFile(const std::filesystem::path& filePath)
{
    assert(commandList && "createTextureFromFile() before init()");

    // 1. Load the image, picking the loader from the extension (WIC needs COM, initialized in wWinMain)
    ScratchImage image;
    const std::filesystem::path ext = filePath.extension();
    HRESULT hr;
    if (_wcsicmp(ext.c_str(), L".dds") == 0)
        hr = LoadFromDDSFile(filePath.c_str(), DDS_FLAGS_NONE, nullptr, image);
    else if (_wcsicmp(ext.c_str(), L".tga") == 0)
        hr = LoadFromTGAFile(filePath.c_str(), nullptr, image);
    else
        hr = LoadFromWICFile(filePath.c_str(), WIC_FLAGS_NONE, nullptr, image);

    if (FAILED(hr))
    {
        LOG_ERROR("Failed to load texture '%ls' (HRESULT 0x%08X)", filePath.c_str(), UINT(hr));
        return nullptr;
    }

    // Only 2D textures (and arrays of them) are supported: 1D, 3D and cubes need a different desc / SRV
    if (image.GetMetadata().dimension != TEX_DIMENSION_TEXTURE2D || image.GetMetadata().IsCubemap())
    {
        LOG_ERROR("Texture '%ls' is not a 2D texture", filePath.c_str());
        return nullptr;
    }

    // PNG, JPEG... load with a single mip level; block-compressed images can't be mipmapped here
    if (image.GetMetadata().mipLevels == 1 && !IsCompressed(image.GetMetadata().format))
    {
        ScratchImage mipChain;
        if (SUCCEEDED(GenerateMipMaps(image.GetImages(), image.GetImageCount(), image.GetMetadata(), TEX_FILTER_DEFAULT, 0, mipChain)))
            image = std::move(mipChain);
    }

    const TexMetadata& metaData = image.GetMetadata();
    LOG("Loaded texture '%ls' (%zux%zu, %zu mips)", filePath.c_str(), metaData.width, metaData.height, metaData.mipLevels);

    // 2. The texture lives in the DEFAULT heap and starts in COPY_DEST, ready to receive the pixels
    D3D12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Tex2D(metaData.format, UINT64(metaData.width), UINT(metaData.height),
        UINT16(metaData.arraySize), UINT16(metaData.mipLevels));

    CD3DX12_HEAP_PROPERTIES defaultHeap(D3D12_HEAP_TYPE_DEFAULT);
    ComPtr<ID3D12Resource> texture;
    if (FAILED(d3d12->getDevice()->CreateCommittedResource(&defaultHeap, D3D12_HEAP_FLAG_NONE, &desc,
        D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&texture))))
    {
        LOG_ERROR("Failed to create texture '%ls'", filePath.c_str());
        return nullptr;
    }

    // 3. Staging buffer in the UPLOAD heap, big enough for every subresource with the row pitch padding
    UINT64 size = GetRequiredIntermediateSize(texture.Get(), 0, UINT(image.GetImageCount()));
    CD3DX12_HEAP_PROPERTIES uploadHeap(D3D12_HEAP_TYPE_UPLOAD);
    CD3DX12_RESOURCE_DESC bufferDesc = CD3DX12_RESOURCE_DESC::Buffer(size);
    ComPtr<ID3D12Resource> stagingBuffer;
    if (FAILED(d3d12->getDevice()->CreateCommittedResource(&uploadHeap, D3D12_HEAP_FLAG_NONE, &bufferDesc,
        D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&stagingBuffer))))
    {
        LOG_ERROR("Failed to create the staging buffer for '%ls'", filePath.c_str());
        return nullptr;
    }

    // One D3D12_SUBRESOURCE_DATA per subresource, in subresource index order: mip levels inside each array item
    std::vector<D3D12_SUBRESOURCE_DATA> subData;
    subData.reserve(image.GetImageCount());
    for (size_t item = 0; item < metaData.arraySize; ++item)
    {
        for (size_t level = 0; level < metaData.mipLevels; ++level)
        {
            const Image* subImg = image.GetImage(level, item, 0);
            D3D12_SUBRESOURCE_DATA data = { subImg->pixels, static_cast<LONG_PTR>(subImg->rowPitch), static_cast<LONG_PTR>(subImg->slicePitch) };
            subData.push_back(data);
        }
    }

    // 4-5. Record the copy (UpdateSubresources maps the staging buffer and copies row by row) and the barrier
    commandAllocator->Reset();
    commandList->Reset(commandAllocator.Get(), nullptr);

    UpdateSubresources(commandList.Get(), texture.Get(), stagingBuffer.Get(), 0, 0, UINT(subData.size()), subData.data());

    CD3DX12_RESOURCE_BARRIER toShaderResource = CD3DX12_RESOURCE_BARRIER::Transition(
        texture.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    commandList->ResourceBarrier(1, &toShaderResource);

    // 6. Submit
    commandList->Close();
    ID3D12CommandList* lists[] = { commandList.Get() };
    d3d12->getCommandQueue()->ExecuteCommandLists(1, lists);

    // 7. Wait for the fence: the staging buffer is released when this function returns, so the copy must be done
    d3d12->flush();

    return texture;
}
