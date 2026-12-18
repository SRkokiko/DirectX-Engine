#include "Globals.h"
#include "ModuleCamera.h"

#include "ModuleD3D12.h"

#include "Keyboard.h"
#include "Mouse.h"

#include <algorithm>

// ---------------------------------------------------------------------------
// Public interface
// ---------------------------------------------------------------------------

ModuleCamera::ModuleCamera(ModuleD3D12* d3d12) : d3d12(d3d12)
{
    assert(d3d12);
}

bool ModuleCamera::init()
{
    resetPose();

    UINT width, height;
    d3d12->getBackBufferSize(width, height);
    resize(width, height);
    return true;
}

void ModuleCamera::update(const FrameTime& time)
{
    // Not the game dt: it is 0 while the clock is stopped, and the camera must stay usable then
    const float dt = time.realDt;

    const Mouse::State mouseState = Mouse::Get().GetState();
    const Keyboard::State keys = Keyboard::Get().GetState();

    updateDragMode(mouseState, keys);
    updateFocusKey(keys);
    updateWheel(mouseState);

    if (dragMode == DragMode::None)
        return;

    updateRotation(mouseState);

    // No flying while orbiting
    if (dragMode == DragMode::Look)
        updateMovement(keys, dt);
}

void ModuleCamera::render()
{
    // Orientation aids: floor grid on the XZ plane and the XYZ axes at the world origin
    if (showGrid)
        dd::xzSquareGrid(-10.0f, 10.0f, 0.0f, 1.0f, dd::colors::LightGray);
    if (showAxes)
        dd::axisTriad(ddConvert(Matrix::Identity), 0.1f, 1.0f);
}

void ModuleCamera::drawGui()
{
    if (ImGui::Button("Reset pose"))
        resetPose();

    ImGui::DragFloat3("Position", &camera.position.x, 0.1f);

    // Vertical FOV is what is stored; the horizontal one follows the aspect, so it changes when the window is resized
    ImGui::SeparatorText("Projection");
    ImGui::SliderAngle("Vertical FOV", &camera.verticalFov, 10.0f, 120.0f);
    float horizontalFov = camera.getHorizontalFov();
    if (ImGui::SliderAngle("Horizontal FOV", &horizontalFov, 10.0f, 150.0f))
        camera.setHorizontalFov(horizontalFov);

    // Keeps near > 0 and far > near, or the projection matrix breaks
    constexpr float MIN_GAP = 0.01f;
    ImGui::DragFloat("Near plane", &camera.nearPlane, 0.01f, 0.001f, camera.farPlane - MIN_GAP, "%.3f", ImGuiSliderFlags_AlwaysClamp);
    ImGui::DragFloat("Far plane", &camera.farPlane, 1.0f, camera.nearPlane + MIN_GAP, 100000.0f, "%.1f", ImGuiSliderFlags_AlwaysClamp);

    ImGui::SeparatorText("Controls");
    ImGui::SliderFloat("Move speed", &moveSpeed, 0.5f, 50.0f, "%.1f u/s", ImGuiSliderFlags_Logarithmic);
    ImGui::SliderFloat("Sprint multiplier", &sprintMultiplier, 1.0f, 10.0f, "x%.1f");
    ImGui::SliderFloat("Wheel speed", &wheelSpeed, 0.1f, 20.0f, "%.1f u/notch", ImGuiSliderFlags_Logarithmic);
    ImGui::SliderFloat("Rotation speed", &rotationSpeed, 0.01f, 1.0f, "%.2f deg/px", ImGuiSliderFlags_Logarithmic);
    ImGui::SliderFloat("Focus radius", &focusRadius, 0.1f, 100.0f, "%.1f", ImGuiSliderFlags_Logarithmic);

    ImGui::SeparatorText("Scene");
    ImGui::Checkbox("Show grid", &showGrid);
    ImGui::Checkbox("Show axes", &showAxes);
    ImGui::ColorEdit3("Background color", &backgroundColor.x);
}

void ModuleCamera::resize(unsigned width, unsigned height)
{
    camera.aspect = float(width) / float(height);
}

// ---------------------------------------------------------------------------
// Private helpers
// ---------------------------------------------------------------------------

void ModuleCamera::resetPose()
{
    camera.lookAt(Vector3(0.0f, 10.0f, 10.0f), Vector3::Zero);
}

void ModuleCamera::updateDragMode(const Mouse::State& mouseState, const Keyboard::State& keys)
{
    const bool alt = keys.LeftAlt || keys.RightAlt;
    const bool uiWantsMouse = ImGui::GetIO().WantCaptureMouse;

    // Start dragging only if the click wasn't on an ImGui window; keep going until the button is released
    DragMode wanted = DragMode::None;
    if (mouseState.leftButton && alt && (dragMode == DragMode::Orbit || !uiWantsMouse))
        wanted = DragMode::Orbit;
    else if (mouseState.rightButton && (dragMode == DragMode::Look || !uiWantsMouse))
        wanted = DragMode::Look;

    if (wanted != dragMode)
    {
        // Relative mode hides the cursor and reports movement as deltas
        Mouse::Get().SetMode(wanted != DragMode::None ? Mouse::MODE_RELATIVE : Mouse::MODE_ABSOLUTE);
        dragMode = wanted;
    }
}

void ModuleCamera::updateFocusKey(const Keyboard::State& keys)
{
    // Edge-triggered so holding the key doesn't re-frame every frame; ignored while typing in ImGui
    if (keys.F && !fWasDown && !ImGui::GetIO().WantCaptureKeyboard)
        focusOnOrigin();
    fWasDown = keys.F;
}

void ModuleCamera::updateWheel(const Mouse::State& mouseState)
{
    // Wheel: dolly along the view direction. A notch is a fixed distance, not a rate, so no dt.
    // The previous value is always updated, or a scroll over a window would be applied later
    const int wheelDelta = mouseState.scrollWheelValue - lastWheel;
    lastWheel = mouseState.scrollWheelValue;
    if (wheelDelta != 0 && (dragMode != DragMode::None || !ImGui::GetIO().WantCaptureMouse))
        camera.translate(Vector3(0.0f, 0.0f, float(wheelDelta) / WHEEL_DELTA * wheelSpeed));
}

void ModuleCamera::updateRotation(const Mouse::State& mouseState)
{
    // Mouse::SetMode takes effect a message later: until then x/y are still absolute screen coordinates, not deltas,
    // so only rotate once the state says it is relative (otherwise the camera spins by the cursor position on the first frame)
    if (mouseState.positionMode != Mouse::MODE_RELATIVE)
        return;

    // Dragging right turns right, dragging down looks down. Mouse deltas are per event, not per second: no dt
    const float radiansPerPixel = XMConvertToRadians(rotationSpeed);
    const float distance = Vector3::Distance(camera.position, focusCenter);
    camera.rotate(-float(mouseState.x) * radiansPerPixel, -float(mouseState.y) * radiansPerPixel);

    // Orbit: after turning, slide back onto the sphere around the focus so it stays centered at the same distance
    if (dragMode == DragMode::Orbit)
        camera.position = focusCenter - camera.getForward() * distance;
}

void ModuleCamera::updateMovement(const Keyboard::State& keys, float dt)
{
    Vector3 direction = Vector3::Zero;
    if (keys.W) direction.z += 1.0f;
    if (keys.S) direction.z -= 1.0f;
    if (keys.D) direction.x += 1.0f;
    if (keys.A) direction.x -= 1.0f;
    if (keys.E) direction.y += 1.0f;
    if (keys.Q) direction.y -= 1.0f;

    if (direction == Vector3::Zero)
        return;

    // Normalized so diagonals aren't faster; scaled by the real dt so the speed doesn't depend on the frame rate
    direction.Normalize();
    const float speed = moveSpeed * (keys.LeftShift || keys.RightShift ? sprintMultiplier : 1.0f);
    camera.translate(direction * speed * dt);
}

void ModuleCamera::focusOnOrigin()
{
    // Distance at which the sphere fits the tighter of the two FOVs
    const float halfFov = 0.5f * std::min(camera.verticalFov, camera.getHorizontalFov());
    const float distance = focusRadius / sinf(halfFov);

    // Keep the current view direction; just back off along it
    camera.position = focusCenter - camera.getForward() * distance;
}
