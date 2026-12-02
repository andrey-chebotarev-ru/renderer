#include "Camera.h"

#include <cmath>
#include <algorithm>

#include "Math.h"
#include "Geometry.h"

Vec3 Camera::getForwardVector() const
{
    return Vec3::normalize(Vec3(cosf(rotation.x) * sinf(rotation.y), -sinf(rotation.x), cosf(rotation.x) * cosf(rotation.y)));
    //return Vec3::normalize(Vec3(sinf(rotation.y), 0, cosf(rotation.y)));
}

Vec3 Camera::getRightVector() const
{
    return Vec3::normalize(Vec3(cosf(rotation.y), 0, -sinf(rotation.y)));
}

Vec3 Camera::getUpVector() const
{
    return Vec3::normalize(Vec3::cross(getRightVector(), getForwardVector()));
}

void Camera::move(const Vec3& dist)
{
    position += dist;

    updateFrustrum();
}

void Camera::pitch(float deg)
{
    float min = Math::degToRad(-90);
    float max = Math::degToRad(90);

    rotation.x += Math::degToRad(deg);
    rotation.x = std::clamp(rotation.x, min, max);

    updateSinCos();
    updateFrustrum();
}

void Camera::yaw(float deg)
{
    rotation.y += Math::degToRad(deg);

    updateSinCos();
    updateFrustrum();
}

void Camera::roll(float deg)
{
    rotation.z += Math::degToRad(deg);

    updateSinCos();
    updateFrustrum();
}

void Camera::updateSinCos()
{
    pitchSin = sinf(-rotation.x);
    pitchCos = cosf(-rotation.x);

    yawSin = sinf(-rotation.y);
    yawCos = cosf(-rotation.y);
    
    rollSin = sinf(-rotation.z);
    rollCos = cosf(-rotation.z);
}

void Camera::updateFrustrum()
{
    float fovSin = sinf(Math::degToRad(fov * 0.5f));
    float fovCos = cosf(Math::degToRad(fov * 0.5f));

    Vec3 forward = getForwardVector();
    Vec3 right = getRightVector();
    Vec3 up = getUpVector();

    Vec3 leftNormal = Vec3::normalize(forward * fovSin + right * fovCos);
    Vec3 rightNormal = Vec3::normalize(forward * fovSin - right * fovCos);
    Vec3 topNormal = Vec3::normalize(forward * fovSin - up * fovCos);
    Vec3 bottomNormal = Vec3::normalize(forward * fovSin + up * fovCos);
    Vec3 nearNormal = forward;
    Vec3 farNormal = -forward;

    Vec3 nearPoint = position + forward * nearPlaneDistance;
    Vec3 farPoint = position + forward * farPlaneDistance;

    frustrum[0] = Plane(nearNormal, Vec3::dot(nearNormal, nearPoint));
    frustrum[1] = Plane(farNormal, Vec3::dot(farNormal, farPoint));
    frustrum[2] = Plane(leftNormal, Vec3::dot(leftNormal, position));
    frustrum[3] = Plane(rightNormal, Vec3::dot(rightNormal, position));
    frustrum[4] = Plane(topNormal, Vec3::dot(topNormal, position));
    frustrum[5] = Plane(bottomNormal, Vec3::dot(bottomNormal, position));
}

bool Camera::aabbInFrustrum(const Bounds::AABB3& aabb) const
{
    for (int i = 0; i < 6; i++) {

        const Plane& plane = frustrum[i];
        Vec3 p;

        p.x = plane.normal.x >= 0 ? aabb.max.x : aabb.min.x;
        p.y = plane.normal.y >= 0 ? aabb.max.y : aabb.min.y;
        p.z = plane.normal.z >= 0 ? aabb.max.z : aabb.min.z;

        if (Geometry::test(p, plane, 0.0f) == Side::Back) {
            return false;
        }
    }

    return true;
}