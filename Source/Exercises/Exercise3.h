#pragma once

#include "Exercise.h"

/**
 * @brief Exercise 3: draws a 3D triangle whose vertices are given in local space and transformed by an MVP matrix.
 */
class Exercise3 : public Exercise
{
public:

    /** @param context Uses d3d12 (device, back buffer size), resources (vertex buffer) and camera (view and projection matrices). */
    explicit Exercise3(const ExerciseContext& context);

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
    void render(ID3D12GraphicsCommandList* commandList) override;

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
