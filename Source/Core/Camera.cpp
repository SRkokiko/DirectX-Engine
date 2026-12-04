#include "Globals.h"
#include "Camera.h"

#include <algorithm>

void Camera::lookAt(const Vector3& position, const Vector3& target)
{
    this->position = position;

    Vector3 dir = target - position;
    dir.Normalize();

    // forward = (-sin(yaw) * cos(pitch), sin(pitch), -cos(yaw) * cos(pitch))
    pitch = std::clamp(asinf(dir.y), -MAX_PITCH, MAX_PITCH);
    yaw = atan2f(-dir.x, -dir.z);
}

void Camera::rotate(float deltaYaw, float deltaPitch)
{
    yaw += deltaYaw;
    pitch = std::clamp(pitch + deltaPitch, -MAX_PITCH, MAX_PITCH);
}

void Camera::translate(const Vector3& local)
{
    position += getRight() * local.x + Vector3::Up * local.y + getForward() * local.z;
}

void Camera::setHorizontalFov(float radians)
{
    verticalFov = 2.0f * atanf(tanf(radians * 0.5f) / aspect);
}

float Camera::getHorizontalFov() const
{
    return 2.0f * atanf(tanf(verticalFov * 0.5f) * aspect);
}

Vector3 Camera::getForward() const
{
    return Vector3::Transform(Vector3::Forward, Quaternion::CreateFromYawPitchRoll(yaw, pitch, 0.0f));
}

Vector3 Camera::getRight() const
{
    return Vector3::Transform(Vector3::Right, Quaternion::CreateFromYawPitchRoll(yaw, pitch, 0.0f));
}

Matrix Camera::getView() const
{
    return Matrix::CreateLookAt(position, position + getForward(), Vector3::Up);
}

Matrix Camera::getProj() const
{
    return Matrix::CreatePerspectiveFieldOfView(verticalFov, aspect, nearPlane, farPlane);
}
