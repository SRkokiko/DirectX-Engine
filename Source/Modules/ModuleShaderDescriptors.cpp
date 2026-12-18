#include "Globals.h"
#include "ModuleShaderDescriptors.h"
#include "ModuleD3D12.h"

ModuleShaderDescriptors::ModuleShaderDescriptors(ModuleD3D12* d3d12) : d3d12(d3d12)
{
    assert(d3d12);
}

bool ModuleShaderDescriptors::init()
{
    ID3D12Device5* device = d3d12->getDevice();

    D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
    heapDesc.NumDescriptors = MAX_DESCRIPTORS;
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

    if (FAILED(device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&heap))))
    {
        LOG_ERROR("Failed to create the shader descriptor heap");
        return false;
    }

    descriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    nextFreeSlot = 0;
    return true;
}

bool ModuleShaderDescriptors::cleanUp()
{
    heap.Reset();
    return true;
}

UINT ModuleShaderDescriptors::allocateDescriptor()
{
    if (nextFreeSlot >= MAX_DESCRIPTORS)
    {
        LOG_ERROR("Shader descriptor heap is full (%u descriptors)", MAX_DESCRIPTORS);
        return INVALID_INDEX;
    }

    return nextFreeSlot++;
}

UINT ModuleShaderDescriptors::createSRV(ID3D12Resource* resource, const D3D12_SHADER_RESOURCE_VIEW_DESC* desc)
{
    // D3D12 only accepts a null resource together with a desc (a null descriptor)
    assert((resource || desc) && "createSRV() needs a resource, or a desc for a null descriptor");

    const UINT index = allocateDescriptor();
    if (index == INVALID_INDEX)
        return INVALID_INDEX;

    d3d12->getDevice()->CreateShaderResourceView(resource, desc, getCPUHandle(index));
    return index;
}

D3D12_CPU_DESCRIPTOR_HANDLE ModuleShaderDescriptors::getCPUHandle(UINT index) const
{
    assert(heap && "getCPUHandle() is only valid between init() and cleanUp()");
    assert(index < nextFreeSlot && "getCPUHandle() of a slot that wasn't allocated");
    return CD3DX12_CPU_DESCRIPTOR_HANDLE(heap->GetCPUDescriptorHandleForHeapStart(), index, descriptorSize);
}

D3D12_GPU_DESCRIPTOR_HANDLE ModuleShaderDescriptors::getGPUHandle(UINT index) const
{
    assert(heap && "getGPUHandle() is only valid between init() and cleanUp()");
    assert(index < nextFreeSlot && "getGPUHandle() of a slot that wasn't allocated");
    return CD3DX12_GPU_DESCRIPTOR_HANDLE(heap->GetGPUDescriptorHandleForHeapStart(), index, descriptorSize);
}
