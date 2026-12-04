#pragma once

#include "Module.h"

class ModuleD3D12;
class ModuleCamera;
class DebugDrawPass;

/**
 * @brief Owns the DebugDrawPass and records everything emitted with the dd:: functions during the frame.
 *
 * Any module can call dd::xzSquareGrid, dd::axisTriad, ... from its render(); nothing is drawn until this
 * module's render() records them once, with the main camera's view and projection.
 *
 * Must be registered after ModuleD3D12, ModuleCamera and ModuleExerciseHub (the modules that emit the primitives) and before
 * ModuleEditor, so the debug primitives end up under the UI.
 *
 * The primitives are drawn into whatever render target is bound when render() runs, and they use the depth
 * test, so a D32_FLOAT depth buffer must be bound (ModuleExerciseHub binds ModuleD3D12::getDsvHandle() every frame).
 */
class ModuleDebugDraw : public Module
{
public:

    /**
     * @param d3d12 Provides the device, the command queue and the frame's command list.
     * @param camera Provides the view and projection matrices the primitives are drawn with.
     */
    ModuleDebugDraw(ModuleD3D12* d3d12, ModuleCamera* camera);
    ~ModuleDebugDraw() override;

    /** @brief Creates the debug draw pass. */
    bool init() override;

    /** @brief Records the primitives emitted this frame. */
    void render() override;

    /** @brief Waits for the GPU and destroys the debug draw pass. */
    bool cleanUp() override;

private:
    ModuleD3D12* d3d12 = nullptr;
    ModuleCamera* camera = nullptr;
    std::unique_ptr<DebugDrawPass> debugDrawPass;
};
