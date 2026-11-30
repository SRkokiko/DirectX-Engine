#include "Globals.h"
#include "ModuleSampler.h"
#include "ModuleD3D12.h"

ModuleSampler::ModuleSampler(ModuleD3D12* d3d12) : d3d12(d3d12)
{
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

D3D12_CPU_DESCRIPTOR_HANDLE ModuleSampler::getCPUHandle(Sampler sampler) const
{
    return CD3DX12_CPU_DESCRIPTOR_HANDLE(samplerHeap->GetCPUDescriptorHandleForHeapStart(), sampler, samplerDescriptorSize);
}

D3D12_GPU_DESCRIPTOR_HANDLE ModuleSampler::getGPUHandle(Sampler sampler) const
{
    return CD3DX12_GPU_DESCRIPTOR_HANDLE(samplerHeap->GetGPUDescriptorHandleForHeapStart(), sampler, samplerDescriptorSize);
}

void ModuleSampler::createDefaultSamplers()
{
    // Indexed by the Sampler enum.
    // ComparisonFunc is NEVER because it is unused for non-comparison filters (anything else makes the debug layer warn)
    const D3D12_SAMPLER_DESC samplers[SAMPLER_COUNT] =
    {
        { // SAMPLER_LINEAR_WRAP
            D3D12_FILTER_MIN_MAG_MIP_LINEAR,
            D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_TEXTURE_ADDRESS_MODE_WRAP,
            0.0f,                           // MipLODBias
            1,                              // MaxAnisotropy
            D3D12_COMPARISON_FUNC_NEVER,
            { 0.0f, 0.0f, 0.0f, 0.0f },     // BorderColor (unused)
            0.0f, D3D12_FLOAT32_MAX         // MinLOD, MaxLOD
        },
        { // SAMPLER_POINT_CLAMP
            D3D12_FILTER_MIN_MAG_MIP_POINT,
            D3D12_TEXTURE_ADDRESS_MODE_CLAMP, D3D12_TEXTURE_ADDRESS_MODE_CLAMP, D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
            0.0f, 1, D3D12_COMPARISON_FUNC_NEVER, { 0.0f, 0.0f, 0.0f, 0.0f }, 0.0f, D3D12_FLOAT32_MAX
        }
    };

    for (UINT i = 0; i < SAMPLER_COUNT; ++i)
        d3d12->getDevice()->CreateSampler(&samplers[i], getCPUHandle(Sampler(i)));
}
