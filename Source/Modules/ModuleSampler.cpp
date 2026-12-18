#include "Globals.h"
#include "ModuleSampler.h"
#include "ModuleD3D12.h"

ModuleSampler::ModuleSampler(ModuleD3D12* d3d12) : d3d12(d3d12)
{
    assert(d3d12);
}

bool ModuleSampler::init()
{
    ID3D12Device5* device = d3d12->getDevice();

    D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
    heapDesc.NumDescriptors = SAMPLER_COUNT;
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER;
    heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

    if (FAILED(device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&samplerHeap))))
    {
        LOG_ERROR("Failed to create the sampler heap");
        return false;
    }

    samplerDescriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);

    createDefaultSamplers();
    return true;
}

bool ModuleSampler::cleanUp()
{
    samplerHeap.Reset();
    return true;
}

D3D12_CPU_DESCRIPTOR_HANDLE ModuleSampler::getCPUHandle(UINT slot) const
{
    assert(samplerHeap && "getCPUHandle() is only valid between init() and cleanUp()");
    assert(slot < SAMPLER_COUNT);
    return CD3DX12_CPU_DESCRIPTOR_HANDLE(samplerHeap->GetCPUDescriptorHandleForHeapStart(), slot, samplerDescriptorSize);
}

D3D12_GPU_DESCRIPTOR_HANDLE ModuleSampler::getGPUHandle(Filter filter, AddressMode addressMode) const
{
    assert(samplerHeap && "getGPUHandle() is only valid between init() and cleanUp()");
    assert(filter >= 0 && filter < FILTER_COUNT && addressMode >= 0 && addressMode < ADDRESS_COUNT);
    return CD3DX12_GPU_DESCRIPTOR_HANDLE(samplerHeap->GetGPUDescriptorHandleForHeapStart(), filter * ADDRESS_COUNT + addressMode, samplerDescriptorSize);
}

void ModuleSampler::createDefaultSamplers()
{
    // Indexed by the Filter and AddressMode enums
    static const D3D12_FILTER filters[FILTER_COUNT] =
    {
        D3D12_FILTER_MIN_MAG_MIP_POINT,
        D3D12_FILTER_MIN_MAG_MIP_LINEAR,
        D3D12_FILTER_ANISOTROPIC
    };

    static const D3D12_TEXTURE_ADDRESS_MODE addressModes[ADDRESS_COUNT] =
    {
        D3D12_TEXTURE_ADDRESS_MODE_WRAP,
        D3D12_TEXTURE_ADDRESS_MODE_MIRROR,
        D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
        D3D12_TEXTURE_ADDRESS_MODE_BORDER
    };

    for (UINT f = 0; f < FILTER_COUNT; ++f)
    {
        for (UINT a = 0; a < ADDRESS_COUNT; ++a)
        {
            D3D12_SAMPLER_DESC desc = {};
            desc.Filter = filters[f];
            desc.AddressU = desc.AddressV = desc.AddressW = addressModes[a];
            desc.MaxAnisotropy = (f == FILTER_ANISOTROPIC) ? 16 : 1; // only used by the anisotropic filter
            desc.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;       // unused for non-comparison filters (anything else makes the debug layer warn)
            desc.BorderColor[0] = 1.0f; desc.BorderColor[1] = 0.0f; desc.BorderColor[2] = 1.0f; desc.BorderColor[3] = 1.0f; // magenta: stands out from the background and the texture
            desc.MinLOD = 0.0f;
            desc.MaxLOD = D3D12_FLOAT32_MAX;
            d3d12->getDevice()->CreateSampler(&desc, getCPUHandle(f * ADDRESS_COUNT + a));
        }
    }
}
