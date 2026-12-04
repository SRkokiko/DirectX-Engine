#pragma once

#include "Module.h"
#include "Core/Camera.h"

class ModuleD3D12;

/**
 * @brief Owns the main Camera: drives it from the keyboard and mouse every frame and keeps its aspect ratio in sync with the window.
 *
 * Controls (like Unity's fly mode): hold the right mouse button and move the mouse to look around, then WASD to move
 * on the camera's plane, Q/E down/up. Shift doubles the speed.
 *
 * It is an editor tool, so it runs on the real frame time (TimeState::realDt) and keeps working while the game clock is stopped.
 *
 * Reads Keyboard::Get()/Mouse::Get() directly, so ModuleInput only has to be created before it.
 * Must be registered after ModuleD3D12 and ModuleInput and before the modules that use the camera (ModuleExerciseHub).
 *
 * TODO: mouse wheel dolly, an editor window for the settings (FOV, planes, speeds), orbit.
 */
class ModuleCamera : public Module
{
public:

    /** @param d3d12 Provides the initial back buffer size, for the aspect ratio. */
    explicit ModuleCamera(ModuleD3D12* d3d12);

    /** @brief Places the camera where the exercises used to look from and sets the initial aspect ratio. */
    bool init() override;

    /** @brief Applies the input to the camera, scaled by time.realDt, not the game dt (which is 0 while stopped). */
    void update(const FrameTime& time) override;

    /** @brief Updates the camera's aspect ratio (so the horizontal FOV follows the window). */
    void resize(unsigned width, unsigned height) override;

    const Camera& getCamera() const { return camera; }

private:
    ModuleD3D12* d3d12 = nullptr;
    Camera camera;

    bool looking = false;

    float moveSpeed = 5.0f;                              // World units per second
    float sprintMultiplier = 2.0f;                       // Applied while Shift is held
    float rotationSpeed = XMConvertToRadians(0.15f);     // Radians per pixel of mouse movement
};
