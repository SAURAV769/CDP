#pragma once
#include "Math.h"
#include "Mesh.h"
#include "Shader.h"
#include "Input.h"
#include "Collision.h"
#include <algorithm>
#include <functional>

class Vehicle {
public:
    void init(Vec3 pos, float yaw, Vec3 bodyColor);

    // driven = true ho to Input se chalti hai (joystick: gas/steer, Jump = handbrake,
    // Sprint = boost). False ho to dheere ruk jati hai.
    void update(float dt, const Input& in, bool driven, const Collision& col, float worldHalf);

    // shaders.world pehle se use() + lights set hone chahiye (World::draw ke baad)
    void draw(ShaderLib& shaders, const Mat4& viewProj, int contextGeneration);

    Vec3 pos() const { return pos_; }
    float yaw() const { return yaw_; }
    float speed() const { return speed_; }           // m/s, aage = +
    Vec3 forward() const { return Vec3(std::sin(yaw_), 0.0f, std::cos(yaw_)); }
    Vec3 exitPoint() const;                           // gaadi ke baayein, jahan player utarta hai
    // Takkar ka asar: paidal ko lagi chot (speed) aur gaadi ki apni takkar
    float impactOn(Vec3 p, float radius) const;       // p par khada paidal is gaadi se takra raha hai? to gaadi ki speed
    float takeImpact() { float v = impact_; impact_ = 0.0f; return v; }
    // ---- Gaadi ka HP ----
    static constexpr float kDamageMinKmh = 60.0f; // is speed (km/h) ya upar takkar par hi damage
    static constexpr float kDamageScale = 2.0f;   // damage ka multiplier (pehle 8.0f tha)
    float maxHp = 300.0f;
    float hp = 300.0f;
    void damage(float d);                         // chot lagi: hp ghatao, bar dikhao
    void addImpact(float v) { impact_ = std::max(impact_, v); }
    bool wrecked() const { return hp <= 0.0f; }
    void tick(float dt);                          // chot ka timer, kharab gaadi ki auto marammat
    float hurtAge() const { return hurtT_; }      // > 0 = abhi chot lagi thi (bar dikhao)
    float hpFrac() const { return std::max(0.0f, std::min(1.0f, hp / maxHp)); }
    void recolor(Vec3 color);        // gaadi ka rang badlo (car store me khareedne par)
        // Gaadi-gaadi takkar: dono ko alag karta hai aur speed badalta hai. True = takrayi.
    bool collideWith(Vehicle& other);
    // Paidal circle (player) ko gaadi se bahar dhakelta hai. True = hilaya.
    bool pushOut(Vec3& p, float radius) const;
    // Traffic AI ke liye: physics ke bina seedha jagah tay karo
    void setPose(Vec3 pos, float yaw, float speed, float steer, float dt) {
        pos_ = pos; yaw_ = yaw; speed_ = speed; steer_ = steer;
        roll_ += speed * dt / 0.35f;
    }
    // ---- Tuning ----
    float maxSpeed = 28.0f;      // ~100 km/h
    float reverseMax = 8.0f;
    float accel = 14.0f;
    float brake = 26.0f;
    float maxSteer = 0.55f;      // radians
    float wheelBase = 2.6f;
    std::function<float(float, float)> groundFn;   // (x, z) -> zameen ki unchai    

private:
    void buildMeshes(Vec3 color);

    Vec3 pos_;
    float yaw_ = 0.0f;           // +Z = aage
    float speed_ = 0.0f;
    float steer_ = 0.0f;         // + = daayein
    float roll_ = 0.0f;          // pahiye ka ghumav
    float pitch_ = 0.0f;         // dhalaan par jhukav (+ = naak upar)
    float impact_ = 0.0f;        // is frame ki sabse badi takkar ki speed
    float hurtT_ = 0.0f, wreckT_ = 0.0f, smokeT_ = 0.0f;
    Mesh smoke_;
    
    Mesh body_, wheel_;
};