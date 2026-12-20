#pragma once
#include "Math.h"
#include <functional>
#include "Collision.h"

class Input;

class Camera {
public:
    // Player ki position do (paon ke neeche). Camera uske peeche smooth follow karta hai.
    void setTarget(Vec3 t) { target_ = t; }
    void snapTo(Vec3 t) { target_ = smooth_ = t; }   // bina smoothing ke seedha wahan

    // Har frame: swipe se ghumana + smooth follow
    void update(float dt, const Input& in);

    Vec3 eye() const;
    Vec3 focus() const;          // jis point ko camera dekh raha hai (kandhe ki unchai par)
    Mat4 view() const;
    Mat4 proj(float aspect) const { return Mat4::perspective(fovy, aspect, nearZ, farZ); }
    Mat4 viewProj(float aspect) const { return proj(aspect) * view(); }

    // Zameen ke plane par camera ki disha. Player movement isi se hoga.
    Vec3 forwardFlat() const { return Vec3(-std::sin(yaw_), 0.0f, -std::cos(yaw_)); }
    Vec3 rightFlat()   const { return Vec3(std::cos(yaw_), 0.0f, -std::sin(yaw_)); }

    float yaw() const { return yaw_; }
    void setYaw(float y) { yaw_ = y; }
    void setOverride(Vec3 eye, Vec3 focus) { ovr_ = true; ovrEye_ = eye; ovrFocus_ = focus; }
    void clearOverride() { ovr_ = false; }

    // ---- Tuning (seedha badal sakte ho) ----
    float distance = 6.5f;        // player se doori
    float focusHeight = 1.6f;     // kitni unchai par dekhe
    float sensitivity = 3.2f;     // radians per poori-screen-height ka swipe
    float followSpeed = 10.0f;    // zyada = tez follow
    float minEyeHeight = 0.5f;    // zameen se itna upar hamesha
    float fovy = 1.05f;           // radians (~60 degree)
    float nearZ = 0.3f, farZ = 200.0f;
    bool  invertY = false;
    std::function<float(float, float)> groundFn;   // camera zameen ke andar na ghuse
    const Collision* collision = nullptr;           // camera deewar ke andar na ghuse
    

private:
    Vec3 target_, smooth_;
    bool ovr_ = false;
    Vec3 ovrEye_, ovrFocus_;
    float yaw_ = 0.0f;
    float pitch_ = 0.35f;         // + = camera upar, neeche dekhta hua
};
