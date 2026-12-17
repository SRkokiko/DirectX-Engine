#pragma once

#include "Module.h"
#include "Core/Camera.h"

// Nested State types can't be forward declared
#include "Keyboard.h"
#include "Mouse.h"

class ModuleD3D12;

/**
 * @brief Owns the main Camera: drives it from the keyboard and mouse every frame and keeps its aspect ratio in sync with the window.
 *
 * Controls (like Unity's fly mode): hold the right mouse button and move the mouse to look around, then WASD to move
 * on the camera's plane, Q/E down/up. Shift doubles the speed. The mouse wheel dollies forward/backward.
 * Alt + left mouse button orbits around the focus point (the world origin for now) and "F" frames it.
 *
 * It is an editor tool, so it runs on the real frame time (TimeState::realDt) and keeps working while the game clock is stopped.
 *
 * Reads Keyboard::Get()/Mouse::Get() directly, so ModuleInput only has to be created before it.
 * Must be registered after ModuleD3D12 and ModuleInput and before the modules that use the camera (ModuleExerciseHub).
 *
 * Emits the ground grid and the world axes (dd:: primitives that ModuleDebugDraw records), so it must be registered before ModuleDebugDraw.
 * Its settings are edited from drawGui(), shown by ViewCamera. It also owns the background color, which ModuleExerciseHub clears with.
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

    // Pieces of update(), in the order they run
    /** @brief Enters/leaves look or orbit mode from the buttons and switches the mouse between absolute and relative. */
    void updateDragMode(const Mouse::State& mouseState, const Keyboard::State& keys);
    /** @brief "F" frames the focus sphere. */
    void updateFocusKey(const Keyboard::State& keys);
    /** @brief Dollies along the view direction. */
    void updateWheel(const Mouse::State& mouseState);
    /** @brief Turns the camera by the mouse delta; while orbiting it also stays on the sphere around the focus. */
    void updateRotation(const Mouse::State& mouseState);
    /** @brief WASD/QE fly movement, scaled by dt. */
    void updateMovement(const Keyboard::State& keys, float dt);

    /** @brief Backs the camera off along its view direction until the focus sphere fits the view. */
    void focusOnOrigin();

    enum class DragMode { None, Look, Orbit };

private:
    ModuleD3D12* d3d12 = nullptr;
    Camera camera;

    DragMode dragMode = DragMode::None;
    bool fWasDown = false;                               // Edge detection for the focus key

    // TODO: replace with the selected object's bounds once there is selection
    Vector3 focusCenter = Vector3::Zero;
    float focusRadius = 2.0f;                            // Used by "F" to decide how far to back off
    int lastWheel = 0;                                   // Mouse::State::scrollWheelValue is cumulative: keep the previous one to get the delta

    float moveSpeed = 5.0f;                              // World units per second
    float sprintMultiplier = 2.0f;                       // Applied while Shift is held
    bool showGrid = true;
    bool showAxes = true;

    float rotationSpeed = 0.15f;                         // Degrees per pixel of mouse movement
    float wheelSpeed = 2.0f;                             // World units per wheel notch

    Color backgroundColor = Color(0.1f, 0.1f, 0.1f, 1.0f);

public:
    // Called by ViewScene every frame it is rendered
    void setSceneHovered(bool hovered) { sceneHovered = hovered; }
    void setSceneSize(unsigned w, unsigned h) { camera.aspect = float(w) / float(h); }

private:
    bool sceneHovered = false;
    bool inputAllowed = false;