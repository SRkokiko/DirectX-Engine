#pragma once

#include "Exercise.h"

/**
 * @brief Exercise 2: draws a 2D triangle whose vertices are given directly in clip space.
 */
class Exercise2 : public Exercise
{
public:

    /** @param context Uses d3d12 (device, back buffer size) and resources (vertex buffer). */
    explicit Exercise2(const ExerciseContext& context);

    /**
     * @brief Creates the vertex buffer (and its view), the root signature and the PSO.
     * @return false if any step fails (the failure is logged).
     */
    bool init() override;

    /**
     * @brief Clears the back buffer and draws the triangle into the frame's command list.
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

    ComPtr<ID3D12Resource> vertexBuffer;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView = {};

    ComPtr<ID3D12RootSignature> rootSignature;
    ComPtr<ID3D12PipelineState> pso;
};
