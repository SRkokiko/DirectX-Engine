#pragma once

#include "Exercise.h"

/**
 * @brief Exercise 1: clears the back buffer to a solid color every frame.
 */
class Exercise1 : public Exercise
{
public:

    /** @param context Uses d3d12, for the current back buffer's RTV. */
    explicit Exercise1(const ExerciseContext& context);

    /**
     * @brief Records a clear of the current back buffer into the frame's command list.
     * Runs between ModuleD3D12::preRender() and postRender(), so the buffer is in RENDER_TARGET state.
     */
    void render(ID3D12GraphicsCommandList* commandList) override;

private:
    ModuleD3D12* d3d12 = nullptr;
};
