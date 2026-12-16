#include "Player.h"
#include <algorithm>
#include <cmath>

static float wrapPi(float a) {
    const float PI = 3.14159265f;
    while (a > PI) a -= 2.0f * PI;
    while (a < -PI) a += 2.0f * PI;
    return a;
}

void Player::init(Vec3 start) {
    pos_ = start;
    vel_ = Vec3(0, 0, 0);
    vy_ = 0;
    if (!built_) {
        buildMeshes();
        built_ = true;
    }
}

void Player::buildMeshes() {
    const Vec3 skin(0.87f, 0.67f, 0.52f);
    const Vec3 shirt(0.95f, 0.40f, 0.55f);
    const Vec3 pants(0.15f, 0.17f, 0.30f);
    const Vec3 shoe(0.95f, 0.95f, 0.95f);
    const Vec3 hair(0.12f, 0.08f, 0.06f);
    const Vec3 visor(0.08f, 0.08f, 0.12f);

    MeshBuilder b;   // dhad + sir
    b.addBox(Vec3(0, 1.10f, 0), Vec3(0.50f, 0.60f, 0.28f), shirt);
    b.addBox(Vec3(0, 1.62f, 0), Vec3(0.30f, 0.30f, 0.30f), skin);
    b.addBox(Vec3(0, 1.80f, -0.01f), Vec3(0.33f, 0.08f, 0.33f), hair);
    b.addBox(Vec3(0, 1.64f, 0.155f), Vec3(0.22f, 0.08f, 0.03f), visor);   // aage ka nishan
    body_.set(b);

    for (int side = -1; side <= 1; side += 2) {
        float x = 0.14f * side;
        MeshBuilder l;
        l.addBox(Vec3(x, 0.45f, 0), Vec3(0.20f, 0.70f, 0.24f), pants);
        l.addBox(Vec3(x, 0.05f, 0.03f), Vec3(0.22f, 0.10f, 0.30f), shoe);
        (side < 0 ? legL_ : legR_).set(l);

        float ax = 0.34f * side;
        MeshBuilder a;
        a.addBox(Vec3(ax, 1.23f, 0), Vec3(0.14f, 0.30f, 0.16f), shirt);
        a.addBox(Vec3(ax, 0.97f, 0), Vec3(0.12f, 0.22f, 0.14f), skin);
        (side < 0 ? armL_ : armR_).set(a);
    }
}

void Player::update(float dt, const Input& in, const Camera& cam, const Collision& col) {
    // ---- Chalne ki disha (camera ke hisaab se) ----
    Vec3 wish = cam.forwardFlat() * in.moveY() + cam.rightFlat() * in.moveX();
    float mag = std::min(1.0f, length(wish));
    Vec3 dir = normalize(wish);

    sprinting_ = in.down(BTN_SPRINT) && mag > 0.1f;
    float speed = (sprinting_ ? runSpeed : walkSpeed) * mag;
    Vec3 target = dir * speed;

    // Smooth tez/ruk (hawa me kam control)
    float accel = onGround_ ? 14.0f : 4.0f;
    float k = 1.0f - std::exp(-accel * dt);
    vel_.x += (target.x - vel_.x) * k;
    vel_.z += (target.z - vel_.z) * k;

    // ---- Jump + gravity ----
    if (in.pressed(BTN_JUMP) && onGround_) {
        vy_ = jumpSpeed;
        onGround_ = false;
    }
    vy_ -= gravity * dt;

    // ---- Move + collision ----
    Vec3 old = pos_;
    pos_.x += vel_.x * dt;
    pos_.z += vel_.z * dt;
    pos_.y += vy_ * dt;

    
    float gy = groundFn ? groundFn(pos_.x, pos_.z) : 0.0f;
    if (pos_.y <= gy) {
        pos_.y = gy;
        vy_ = 0.0f;
        onGround_ = true;
    } else if (onGround_ && vy_ <= 0.0f && pos_.y - gy < 0.4f) {
        pos_.y = gy;               // dhalaan utarte waqt zameen se chipke raho
        vy_ = 0.0f;
    } else {
        onGround_ = false;
    }
    
    
    col.resolveCircle(pos_, radius, height);

    pos_.x = std::max(-worldHalfSize, std::min(worldHalfSize, pos_.x));
    pos_.z = std::max(-worldHalfSize, std::min(worldHalfSize, pos_.z));

    // Deewar se takrane par us disha ki speed khatam (deewar ke saath sarakna chalta rahega)
    if (dt > 0.0f) {
        vel_.x = (pos_.x - old.x) / dt;
        vel_.z = (pos_.z - old.z) / dt;
    }

    // ---- Chehra chalne ki disha me ghumao ----
    float hv = std::sqrt(vel_.x * vel_.x + vel_.z * vel_.z);
    if (hv > 0.3f && mag > 0.05f) {
        float targetYaw = std::atan2(vel_.x, vel_.z);
        yaw_ += wrapPi(targetYaw - yaw_) * (1.0f - std::exp(-12.0f * dt));
    }

    // ---- Walk animation ----
    float targetAmp = onGround_ ? std::min(1.0f, hv / runSpeed) * 0.95f : 0.25f;
    swingAmp_ += (targetAmp - swingAmp_) * (1.0f - std::exp(-10.0f * dt));
    if (onGround_) phase_ += hv * dt * 1.8f;
}

void Player::draw(ShaderLib& sh, const Mat4& vp, int gen) {
    Mat4 base = Mat4::translate(pos_) * Mat4::rotateY(yaw_);
    float swing = std::sin(phase_) * swingAmp_;

    auto part = [&](Mesh& m, Vec3 pivot, float ang) {
        Mat4 model = base * Mat4::translate(pivot) * Mat4::rotateX(ang)
                   * Mat4::translate(pivot * -1.0f);
        sh.world.setMat4("uMVP", vp * model);
        sh.world.setMat4("uModel", model);
        m.draw(gen);
    };

    part(body_, Vec3(0, 0, 0), 0.0f);
    part(legL_, Vec3(-0.14f, 0.80f, 0), swing);
    part(legR_, Vec3( 0.14f, 0.80f, 0), -swing);
    part(armL_, Vec3(-0.34f, 1.38f, 0), -swing);
    part(armR_, Vec3( 0.34f, 1.38f, 0), swing);
}