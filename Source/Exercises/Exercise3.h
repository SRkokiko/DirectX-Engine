#pragma once

#include "Modules/Module.h"

class ModuleD3D12;
class ModuleResources;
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
     * @param camera Provides the view and projection matrices.
     */
    Exercise3(ModuleD3D12* d3d12, ModuleResources* resources, ModuleCamera* camera);

    /**
     * @brief Creates the vertex buffer (and its view), the root signature and the PSO.
     * @return false if any step fails (the failure is logged).
     */
    bool init() override;

    /**
     * @brief Draws the triangle into the render target and depth buffer the hub bound.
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
    ModuleCamera* camera = nullptr;

    ComPtr<ID3D12Resource> vertexBuffer;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView = {};

    ComPtr<ID3D12RootSignature> rootSignature;
    ComPtr<ID3D12PipelineState> pso;
};
