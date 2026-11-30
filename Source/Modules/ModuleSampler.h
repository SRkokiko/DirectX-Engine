#pragma once

#include "Module.h"

class ModuleD3D12;

/**
 * @brief Owns the shader-visible sampler heap (dynamic samplers) and the samplers written in it.
 *
 * Samplers can't share a heap with SRVs, so this is the sibling of ModuleShaderDescriptors: bind both heaps
 * together with SetDescriptorHeaps, then point the sampler descriptor table at getGPUHandle().
 */
class ModuleSampler : public Module
{
public:

    /** @brief Slots of the samplers in the heap. */
    enum Sampler
    {
        SAMPLER_LINEAR_WRAP = 0,
        SAMPLER_POINT_CLAMP,
        SAMPLER_COUNT
    };

    /**
     * @param d3d12 Provides the device; must outlive this module.
     */
    explicit ModuleSampler(ModuleD3D12* d3d12);

    /** @brief Creates the heap and writes the default samplers in it. */
    bool init() override;

    /** @brief Releases the heap. */
    bool cleanUp() override;

    /** @brief CPU handle of a sampler slot, used to write a sampler into it. */
    D3D12_CPU_DESCRIPTOR_HANDLE getCPUHandle(Sampler sampler) const;

    /** @brief GPU handle of a sampler slot, to pass to SetGraphicsRootDescriptorTable. */
    D3D12_GPU_DESCRIPTOR_HANDLE getGPUHandle(Sampler sampler) const;

    /** @brief The heap, to bind with SetDescriptorHeaps before setting any descriptor table. */
    ID3D12DescriptorHeap* getHeap() const { return samplerHeap.Get(); }

private:
    void createDefaultSamplers();

private:
    ModuleD3D12* d3d12 = nullptr;

    ComPtr<ID3D12DescriptorHeap> samplerHeap;
    UINT samplerDescriptorSize = 0;
};
