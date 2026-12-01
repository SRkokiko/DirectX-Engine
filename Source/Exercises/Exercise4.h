#pragma once

#include "Modules/Module.h"

class ModuleD3D12;
class ModuleResources;
class ModuleShaderDescriptors;
class ModuleSampler;
class ModuleDebugDraw;

/**
 * @brief Exercise 4: draws a quad at the origin with texture coordinates outside [0, 1] (to show the address modes),
 * transformed by an MVP matrix, and textured with dog.dds. Selectable samplers come in a later task.
 */
class Exercise4 : public Module
{
public:

    /**
     * @param d3d12 Provides the device and the frame's command list.
     * @param resources Used to create the vertex buffer and load the texture.
     * @param shaderDescriptors Provides the heap slot for the texture's SRV.
     * @param samplers Provides the sampler heap and the sampler used to read the texture.
     * @param debugDraw Records the grid and axes this exercise emits.
     */
    Exercise4(ModuleD3D12* d3d12, ModuleResources* resources, ModuleShaderDescriptors* shaderDescriptors, ModuleSampler* samplers, ModuleDebugDraw* debugDraw);

    /**
     * @brief Creates the vertex buffer (and its view), loads the texture and its SRV, the root signature and the PSO.
     * @return false if any step fails (the failure is logged).
     */
    bool init() override;

    /**
     * @brief Binds the depth buffer, draws the quad and emits the debug grid and axes, which ModuleDebugDraw
     * records at the end of the frame.
     * Runs between ModuleD3D12::preRender() and postRender(), which handle the list reset,
     * the PRESENT <-> RENDER_TARGET barriers and the submission.
     */
    void render() override;

    /** @brief Releases the buffer, texture, root signature and PSO. */
    bool cleanUp() override;

private:
    bool createVertexBuffer();
    bool createTexture();
    bool createRootSignature();
    bool createPSO();

private:
    ModuleD3D12* d3d12 = nullptr;
    ModuleResources* resources = nullptr;
    ModuleShaderDescriptors* shaderDescriptors = nullptr;
    ModuleSampler* samplers = nullptr;
    ModuleDebugDraw* debugDraw = nullptr;

    ComPtr<ID3D12Resource> vertexBuffer;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView = {};

    ComPtr<ID3D12Resource> texture;
    UINT textureSrvIndex = 0; // slot of the texture's SRV in the ModuleShaderDescriptors heap

    ComPtr<ID3D12RootSignature> rootSignature;
    ComPtr<ID3D12PipelineState> pso;
};
