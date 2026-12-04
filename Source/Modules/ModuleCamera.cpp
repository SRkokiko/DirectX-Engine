#include "Globals.h"
#include "ModuleCamera.h"

#include "ModuleD3D12.h"

#include "Keyboard.h"
#include "Mouse.h"

ModuleCamera::ModuleCamera(ModuleD3D12* d3d12) : d3d12(d3d12)
{
}

bool ModuleCamera::init()
{
    camera.lookAt(Vector3(0.0f, 10.0f, 10.0f), Vector3::Zero);

    UINT width, height;
    d3d12->getBackBufferSize(width, height);
    resize(width, height);
    return true;
}

void ModuleCamera::update(const FrameTime& time)
{
    // Not the game dt: it is 0 while the clock is stopped, and the camera must stay usable then
    const float dt = time.realDt;

    Mouse& mouse = Mouse::Get();
    const Mouse::State mouseState = mouse.GetState();

    // Start looking only if the click wasn't on an ImGui window; keep looking until the button is released
    const bool wantsLook = mouseState.rightButton && (looking || !ImGui::GetIO().WantCaptureMouse);

    if (wantsLook != looking)
    {
        // Relative mode hides the cursor and reports movement as deltas
        mouse.SetMode(wantsLook ? Mouse::MODE_RELATIVE : Mouse::MODE_ABSOLUTE);
        looking = wantsLook;
    }

    if (!looking)
        return;

    // Dragging right turns right, dragging down looks down. Mouse deltas are per event, not per second: no dt
    camera.rotate(-float(mouseState.x) * rotationSpeed, -float(mouseState.y) * rotationSpeed);

    const Keyboard::State keys = Keyboard::Get().GetState();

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

void ModuleCamera::resize(unsigned width, unsigned height)
{
    camera.aspect = float(width) / float(height);
}
