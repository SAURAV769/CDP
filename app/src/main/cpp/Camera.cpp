#include <cstring>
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
    if (ovr_) return ovrEye_;

    // Wahi input to wahi jawab: collision ka kharcha har baar nahi
    const float key[8] = {smooth_.x, smooth_.y, smooth_.z, yaw_, pitch_, distance, focusHeight, minEyeHeight};
    if (eyeOk_ && std::memcmp(key, eyeKey_, sizeof(key)) == 0) return eyeCache_;

    float cp = std::cos(pitch_);
    Vec3 dir(std::sin(yaw_) * cp, std::sin(pitch_), std::cos(yaw_) * cp);
    Vec3 f = focus();
    Vec3 e = f + dir * distance;

    if (collision) {
        const float margin = 0.25f;
        e = collision->clipSegment(f, e, margin);                  // pehli deewar par ruko

        // Deewar ke bahut paas ho gaye to camera upar uthao (player ke sir ke andar na aaye)
        float hd = std::sqrt((e.x - f.x) * (e.x - f.x) + (e.z - f.z) * (e.z - f.z));
        if (hd < 1.5f) {
            e.y += (1.5f - hd);
            e = collision->clipSegment(f, e, margin);              // chhat se na takraye
        }
    }

    float minY = groundFn ? groundFn(e.x, e.z) + 0.6f : minEyeHeight;
    if (e.y < minY) e.y = minY;

    std::memcpy(eyeKey_, key, sizeof(key));
    eyeCache_ = e;
    eyeOk_ = true;
    return e;
}

Mat4 Camera::view() const {
    Vec3 e = eye(), f = focus();
    Vec3 fwd = normalize(f - e);
    Vec3 up(0.0f, 1.0f, 0.0f);

    // Camera lagbhag seedha upar/neeche dekhe to "upar" ki disha player ke aage wali ho,
    // warna screen ulti ghoom jati hai
    float steep = std::fabs(fwd.y);
    if (steep > 0.85f) {
        float k = std::min(1.0f, (steep - 0.85f) / 0.14f);
        Vec3 ff = forwardFlat();
        if (fwd.y > 0.0f) ff = ff * -1.0f;
        up = normalize(up * (1.0f - k) + ff * k);
    }
    return Mat4::lookAt(e, f, up);
}