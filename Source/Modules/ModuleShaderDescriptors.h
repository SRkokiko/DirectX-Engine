#pragma once

#include "Module.h"

class ModuleD3D12;

/**
 * @brief Owns the single shader-visible CBV/SRV/UAV heap and hands out its slots.
 *
 * Only one heap of this type can be bound to the command list at a time, so every shader-visible
 * descriptor lives here. Slots are given out in order and never freed individually.
 *
 * TODO: no memory management yet. Slots are only recovered by reset(), so an exercise that is created
 * and destroyed repeatedly leaks one slot per creation. Needs a free list or per-frame ring allocation.
 */
class ModuleShaderDescriptors : public Module
{
public:

    static constexpr UINT MAX_DESCRIPTORS = 256;
    static constexpr UINT INVALID_INDEX = UINT_MAX;

    /**
     * @param d3d12 Provides the device; must outlive this module.
     */
    explicit ModuleShaderDescriptors(ModuleD3D12* d3d12);

    /** @brief Creates the shader-visible heap. */
    bool init() override;

    /** @brief Releases the heap. */
    bool cleanUp() override;

    /**
     * @brief Reserves the next free slot.
     * @return Index of the slot, or INVALID_INDEX if the heap is full (logged).
     */
    UINT allocateDescriptor();

    /**
     * @brief Reserves the next free slot and writes an SRV for the given texture in it.
     * @param resource Texture to read from the shader.
     * @param desc Describes how it is read; null for the default view of the whole resource (all mips).
     * @return Index of the slot, or INVALID_INDEX if the heap is full.
     */
    UINT createSRV(ID3D12Resource* resource, const D3D12_SHADER_RESOURCE_VIEW_DESC* desc = nullptr);

    /** @brief CPU handle of a slot, used to write a descriptor into it. */
    D3D12_CPU_DESCRIPTOR_HANDLE getCPUHandle(UINT index) const;

    /** @brief GPU handle of a slot, to pass to SetGraphicsRootDescriptorTable (first descriptor of the table). */
    D3D12_GPU_DESCRIPTOR_HANDLE getGPUHandle(UINT index) const;

    /** @brief The heap, to bind with SetDescriptorHeaps before setting any descriptor table. */
    ID3D12DescriptorHeap* getHeap() const { return heap.Get(); }

    /**
     * @brief Makes every slot free again. Only safe once the GPU has finished with all the descriptors
     * (e.g. after the frame's fence has signalled), and nobody may keep using the old indices.
     */
    void reset() { nextFreeSlot = 0; }

private:
    ModuleD3D12* d3d12 = nullptr;

    ComPtr<ID3D12DescriptorHeap> heap;
    UINT descriptorSize = 0;
    UINT nextFreeSlot = 0;
};
