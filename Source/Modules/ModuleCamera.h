#pragma once

#include "Module.h"
#include "Core/Camera.h"

class ModuleD3D12;

/**
 * @brief Owns the main Camera: drives it from the keyboard and mouse every frame and keeps its aspect ratio in sync with the window.
 *
 * Controls (like Unity's fly mode): hold the right mouse button and move the mouse to look around, then WASD to move
 * on the camera's plane, Q/E down/up. Shift doubles the speed. The mouse wheel dollies forward/backward.
 *
 * It is an editor tool, so it runs on the real frame time (TimeState::realDt) and keeps working while the game clock is stopped.
 *
 * Reads Keyboard::Get()/Mouse::Get() directly, so ModuleInput only has to be created before it.
 * Must be registered after ModuleD3D12 and ModuleInput and before the modules that use the camera (ModuleExerciseHub).
 *
 * Emits the ground grid and the world axes (dd:: primitives that ModuleDebugDraw records), so it must be registered before ModuleDebugDraw.
 * Its settings are edited from drawGui(), shown by ViewCamera. It also owns the background color, which ModuleExerciseHub clears with.
 *
 * TODO: orbit.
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

    /** @brief Emits the grid and the axes, if enabled. */
    void render() override;

    /** @brief Builds the camera settings: pose, FOVs, planes, speeds and background color. */
    void drawGui() override;

    /** @brief Updates the camera's aspect ratio (so the horizontal FOV follows the window). */
    void resize(unsigned width, unsigned height) override;

    const Camera& getCamera() const { return camera; }

    /** @brief Color the back buffer is cleared with each frame. */
    const Color& getBackgroundColor() const { return backgroundColor; }

private:
    void resetPose();

private:
    ModuleD3D12* d3d12 = nullptr;
    Camera camera;

    bool looking = false;
    int lastWheel = 0;                                   // Mouse::State::scrollWheelValue is cumulative: keep the previous one to get the delta

    float moveSpeed = 5.0f;                              // World units per second
    float sprintMultiplier = 2.0f;                       // Applied while Shift is held
    bool showGrid = true;

    float rotationSpeed = 0.15f;                         // Degrees per pixel of mouse movement
    float wheelSpeed = 2.0f;                             // World units per wheel notch

    Color backgroundColor = Color(0.1f, 0.1f, 0.1f, 1.0f);
};
