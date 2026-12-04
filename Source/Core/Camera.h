#pragma once

#include "Globals.h"

/**
 * @brief A free-look perspective camera: pure math, no input, no D3D12 and no ImGui. Right-handed, Y up, looking down -Z at yaw = pitch = 0.
 *
 * ModuleCamera owns one and drives it, but anything can own more (a shadow-casting light, an editor preview...).
 * The vertical FOV is the stored one; the horizontal FOV is derived from it and the aspect ratio, so a window resize
 * widens or narrows the horizontal FOV while the vertical one stays put.
 */
class Camera
{
public:

    /** @brief Places the camera and aims it at `target`. */
    void lookAt(const Vector3& position, const Vector3& target);

    /** @brief Adds to yaw (around world Y, positive turns left) and pitch (positive looks up). Pitch is clamped to +-MAX_PITCH. */
    void rotate(float deltaYaw, float deltaPitch);

    /** @brief Moves along the camera's own axes: x = right, y = up (world), z = forward. */
    void translate(const Vector3& local);

    /** @brief Converts to the stored vertical FOV with the current aspect, so it only holds until the aspect changes. */
    void setHorizontalFov(float radians);

    Vector3 getForward() const;
    Vector3 getRight() const;
    float getYaw() const { return yaw; }
    float getPitch() const { return pitch; }
    float getHorizontalFov() const;

    /** @brief SimpleMath convention (row-major, pre-multiplied): transpose before uploading to HLSL. */
    Matrix getView() const;
    Matrix getProj() const;

    /** @brief Pitch limit, just short of straight up/down so the view never flips. */
    static constexpr float MAX_PITCH = XMConvertToRadians(89.0f);

    // Plain settings: nothing to validate, and public so the editor window can bind widgets straight to them
    Vector3 position = Vector3::Zero;
    float verticalFov = XM_PIDIV4;   // Radians. Stays fixed on resize; the horizontal FOV follows the aspect
    float aspect = 16.0f / 9.0f;
    float nearPlane = 0.1f;
    float farPlane = 1000.0f;

private:
    // Private so the pitch clamp can't be bypassed: go through rotate()/lookAt()
    float yaw = 0.0f;
    float pitch = 0.0f;
};
