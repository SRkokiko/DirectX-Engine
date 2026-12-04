#pragma once

#include "Modules/Module.h"

class ModuleD3D12;
class ModuleResources;
class ModuleDebugDraw;
class ModuleCamera;

/**
 * @brief Exercise 3: draws a 3D triangle whose vertices are given in local space and transformed by an MVP matrix.
 */
class Exercise3 : public Module
{
public:

    /**
     * @param d3d12 Provides the device and the frame's command list.
     * @param resources Used to create the vertex buffer.
     * @param debugDraw Records the grid and axes this exercise emits.
     * @param camera Provides the view and projection matrices.
     */
    Exercise3(ModuleD3D12* d3d12, ModuleResources* resources, ModuleDebugDraw* debugDraw, ModuleCamera* camera);

    /**
     * @brief Creates the vertex buffer (and its view), the root signature and the PSO.
     * @return false if any step fails (the failure is logged).
     */
    bool init() override;

    /**
     * @brief Binds the depth buffer, draws the triangle and emits the debug grid and axes, which ModuleDebugDraw
     * records at the end of the frame.
     * Runs between ModuleD3D12::preRender() and postRender(), which handle the list reset,
     * the PRESENT <-> RENDER_TARGET barriers and the submission.
     */
    void render() override;

    /** @brief Releases the buffer, root signature and PSO. */
    bool cleanUp() override;

private:
    bool createVertexBuffer();
    bool createRootSignature();
    bool createPSO();

private:
    ModuleD3D12* d3d12 = nullptr;
    ModuleResources* resources = nullptr;
    ModuleDebugDraw* debugDraw = nullptr;
    ModuleCamera* camera = nullptr;

    ComPtr<ID3D12Resource> vertexBuffer;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView = {};

    ComPtr<ID3D12RootSignature> rootSignature;
    ComPtr<ID3D12PipelineState> pso;
};
