#include "Camera.h"
#include "Input.h"
#include <algorithm>
#include <cmath>

static const float kMinPitch = -0.90f;   // thoda neeche se upar dekhna
static const float kMaxPitch = 1.25f;    // lagbhag upar se

void Camera::update(float dt, const Input& in) {
    // Right swipe = right ghumo. Upar swipe = upar dekho.
    yaw_ -= in.lookX() * sensitivity;
    pitch_ += in.lookY() * sensitivity * (invertY ? -1.0f : 1.0f);
    pitch_ = std::max(kMinPitch, std::min(kMaxPitch, pitch_));
    yaw_ = std::fmod(yaw_, 6.2831853f);

    // Frame-rate se alag smooth follow
    float k = 1.0f - std::exp(-followSpeed * dt);
    smooth_ = smooth_ + (target_ - smooth_) * k;
}

Vec3 Camera::focus() const {
        if (ovr_) return ovrEye_;
    return smooth_ + Vec3(0.0f, focusHeight, 0.0f);
}

Vec3 Camera::eye() const {
    if (ovr_) return ovrFocus_;
    float cp = std::cos(pitch_);
    Vec3 dir(std::sin(yaw_) * cp, std::sin(pitch_), std::cos(yaw_) * cp);
    Vec3 e = focus() + dir * distance;
    float minY = groundFn ? groundFn(e.x, e.z) + 0.6f : minEyeHeight;
    if (e.y < minY) e.y = minY;
    return e;
}

Mat4 Camera::view() const {
    return Mat4::lookAt(eye(), focus(), Vec3(0.0f, 1.0f, 0.0f));
}