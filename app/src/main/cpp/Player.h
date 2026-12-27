#pragma once
#include "Math.h"
#include "Mesh.h"
#include "Shader.h"
#include "Camera.h"
#include "Input.h"
#include "Collision.h"
#include <functional>


class Player {
public:
    void init(Vec3 start);
    void teleport(Vec3 p) { pos_ = p; vel_ = Vec3(0, 0, 0); vy_ = 0; }
    void nudge(Vec3 p) { pos_.x = p.x; pos_.z = p.z; }   // sirf jagah badlo (speed na ruke)
    void update(float dt, const Input& in, const Camera& cam, const Collision& col);

    // shaders.world pehle se use() + lights set hone chahiye (caller karta hai)
    void draw(ShaderLib& shaders, const Mat4& viewProj, int contextGeneration);

    Vec3 pos() const { return pos_; }
    float yaw() const { return yaw_; }
    bool onGround() const { return onGround_; }
    bool sprinting() const { return sprinting_; }
    std::function<float(float, float)> groundFn;   // (x, z) -> zameen ki unchai

    // ---- Tuning ----
    float walkSpeed = 4.5f;       // meter/second
    float runSpeed = 8.0f;
    float jumpSpeed = 7.0f;
    float gravity = 22.0f;
    float radius = 0.4f;
    float height = 1.8f;
    float worldHalfSize = 97.0f;  // is se bahar nahi ja sakta (zameen 100 tak hai)

    // Weapons
    enum class Weapon { PISTOL, RIFLE, SHOTGUN };
    Weapon currentWeapon = Weapon::PISTOL;
    float weaponSwitchDelay = 0.0f;

private:
    void buildMeshes();

    Vec3 pos_;
    Vec3 vel_;          // sirf X/Z me use hota hai
    float vy_ = 0;
    float yaw_ = 0;     // player ka chehra kis taraf (+Z = aage)
    bool onGround_ = true;
    bool sprinting_ = false;

    // walking animation
    float phase_ = 0;
    float swingAmp_ = 0;

    Mesh body_, legL_, legR_, armL_, armR_;
    bool built_ = false;
};