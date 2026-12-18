#pragma once

#include "Core/FrameTime.h"

class ModuleD3D12;
class ModuleResources;
class ModuleShaderDescriptors;
class ModuleSampler;
class ModuleCamera;

/**
 * @brief The services an exercise may use, bundled so every exercise constructor takes the same single parameter.
 * Each exercise copies the pointers it needs and documents which ones in its constructor. They all outlive the exercises.
 */
struct ExerciseContext
{
    ModuleD3D12* d3d12 = nullptr;                       // Device, back buffer size
    ModuleResources* resources = nullptr;               // Buffers and textures
    ModuleShaderDescriptors* shaderDescriptors = nullptr; // Heap slots for SRVs
    ModuleSampler* samplers = nullptr;                  // Sampler heap
    ModuleCamera* camera = nullptr;                     // View and projection matrices
};

/**
 * @brief Base class for the exercises ModuleExerciseHub hosts.
 *
 * Not a Module: exercises are created and destroyed at runtime from the "Exercises" menu (the hub's ToggleList),
 * always between frames, and get no resize or pre/post render calls.
 */
class Exercise
{
public:

    virtual ~Exercise() = default;

    /**
     * @brief Creates the exercise's GPU resources, right after construction.
     * @return false if any step fails (the failure is logged); the hub then destroys it and unticks it.
     */
    virtual bool init()
    {
        return true;
    }

    /**
     * @brief Called once per frame before rendering.
     * @param time Multiply simulation movement by time.dt (0 while the clock is stopped).
     */
    virtual void update(const FrameTime& time)
    {
    }

    /**
     * @brief Records the exercise's draws into the render target and depth buffer the hub bound.
     * Runs between ModuleD3D12::preRender() and postRender(), which handle the list reset,
     * the PRESENT <-> RENDER_TARGET barriers and the submission.
     */
    virtual void render(ID3D12GraphicsCommandList* commandList) = 0;

    /**
     * @brief Builds the exercise's own ImGui window, if it has controls. Called by ViewExerciseControls from
     * ModuleEditor::render(), so it runs inside the ImGui frame.
     */
    virtual void drawGui()
    {
    }

    /** @brief Releases the exercise's GPU resources; the hub has already waited for the GPU. */
    virtual bool cleanUp()
    {
        return true;
    }
};
