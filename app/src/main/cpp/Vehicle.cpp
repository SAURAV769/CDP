#include "Vehicle.h"
#include "Math.h"
#include <algorithm>
#include <cmath>


// Gol pahiya: axle X ke saath, radius 0.35, chaudai 0.28. Bahar teeliyan taaki ghumta dikhe.
static void addWheel(MeshBuilder& w) {
    const int N = 14;
    const float R = 0.35f, hw = 0.14f, hubR = 0.19f;
    const float TAU = 6.2831853f;
    const Vec3 tyre(0.08f, 0.08f, 0.09f);
    const Vec3 hub(0.70f, 0.70f, 0.75f);
    const Vec3 spoke(0.88f, 0.88f, 0.92f);

    for (int i = 0; i < N; i++) {
        float a0 = i * TAU / N, a1 = (i + 1) * TAU / N;
        float y0 = R * std::cos(a0), z0 = R * std::sin(a0);
        float y1 = R * std::cos(a1), z1 = R * std::sin(a1);

        // Tyre ka gola (bahar ki taraf)
        w.addQuad(Vec3(-hw, y0, z0), Vec3(-hw, y1, z1), Vec3(hw, y1, z1), Vec3(hw, y0, z0), tyre);

        // Dono taraf ki side
        w.addTri(Vec3(hw, 0, 0), Vec3(hw, y0, z0), Vec3(hw, y1, z1), tyre);
        w.addTri(Vec3(-hw, 0, 0), Vec3(-hw, y1, z1), Vec3(-hw, y0, z0), tyre);

        // Hub (beech ki chamakti gol plate)
        float hy0 = hubR * std::cos(a0), hz0 = hubR * std::sin(a0);
        float hy1 = hubR * std::cos(a1), hz1 = hubR * std::sin(a1);
        float hx = hw + 0.012f;
        w.addTri(Vec3(hx, 0, 0), Vec3(hx, hy0, hz0), Vec3(hx, hy1, hz1), hub);
        w.addTri(Vec3(-hx, 0, 0), Vec3(-hx, hy1, hz1), Vec3(-hx, hy0, hz0), hub);
    }

    // Teeliyan (cross) dono taraf: pahiya ghoomne par ye ghoomti dikhti hain
    for (int s = -1; s <= 1; s += 2) {
        float x = s * (hw + 0.026f);
        w.addBox(Vec3(x, 0, 0), Vec3(0.02f, 0.62f, 0.06f), spoke);
        w.addBox(Vec3(x, 0, 0), Vec3(0.02f, 0.06f, 0.62f), spoke);
    }
}

void Vehicle::init(Vec3 pos, float yaw, Vec3 color) {
    pos_ = pos;
    yaw_ = yaw;
    speed_ = 0.0f;
    steer_ = 0.0f;
    roll_ = 0.0f;
    hp = maxHp;
    hurtT_ = wreckT_ = 0.0f;
    buildMeshes(color);
}

void Vehicle::buildMeshes(Vec3 color) {
    const Vec3 glass(0.10f, 0.14f, 0.22f);
    const Vec3 head(1.0f, 0.95f, 0.70f);
    const Vec3 tail(0.90f, 0.10f, 0.10f);
    const Vec3 bumper(0.18f, 0.18f, 0.20f);

    MeshBuilder b;
    b.addBox(Vec3(0, 0.55f, 0), Vec3(1.8f, 0.55f, 4.2f), color);               // dhancha
    b.addBox(Vec3(0, 1.07f, -0.25f), Vec3(1.5f, 0.50f, 2.1f), glass);          // sheeshe
    b.addBox(Vec3(0, 1.36f, -0.25f), Vec3(1.55f, 0.08f, 2.0f), color);         // chhat
    b.addBox(Vec3(-0.60f, 0.65f, 2.11f), Vec3(0.42f, 0.20f, 0.05f), head);     // headlights
    b.addBox(Vec3( 0.60f, 0.65f, 2.11f), Vec3(0.42f, 0.20f, 0.05f), head);
    b.addBox(Vec3(-0.62f, 0.68f, -2.11f), Vec3(0.42f, 0.18f, 0.05f), tail);    // taillights
    b.addBox(Vec3( 0.62f, 0.68f, -2.11f), Vec3(0.42f, 0.18f, 0.05f), tail);
    b.addBox(Vec3(0, 0.33f, 2.15f), Vec3(1.8f, 0.20f, 0.15f), bumper);         // bumpers
    b.addBox(Vec3(0, 0.33f, -2.15f), Vec3(1.8f, 0.20f, 0.15f), bumper);
    body_.set(b);

    MeshBuilder w;
    addWheel(w);
    wheel_.set(w);

    MeshBuilder sm;                                   // dhuan ka gola
    sm.addBox(Vec3(0, 0, 0), Vec3(0.6f, 0.6f, 0.6f), Vec3(0.30f, 0.30f, 0.33f));
    smoke_.set(sm);
}

Vec3 Vehicle::exitPoint() const {
    Vec3 left(std::cos(yaw_), 0.0f, -std::sin(yaw_));
    return pos_ + left * 2.4f;
}

void Vehicle::update(float dt, const Input& in, bool driven, const Collision& col, float worldHalf) {
    float throttle = driven ? in.moveY() : 0.0f;
    float steerIn = driven ? in.moveX() : 0.0f;
    bool boost = driven && in.down(BTN_SPRINT);

    tick(dt);
    const bool broken = (hp <= 0.0f);                // kharab gaadi: chal nahi sakti
    if (broken) { throttle = 0.0f; steerIn = 0.0f; handbrake = false; boost = false; }

    float vmax = boost ? maxSpeed * 1.35f : maxSpeed;
    float acc = boost ? accel * 1.5f : accel;

    // ---- Gas / brake / reverse ----
    if (throttle > 0.05f) {
        if (speed_ < -0.5f) speed_ += brake * dt;
        else speed_ += throttle * acc * std::max(0.0f, 1.0f - speed_ / vmax) * dt;
    } else if (throttle < -0.05f) {
        if (speed_ > 0.5f) speed_ -= brake * dt;
        else speed_ += throttle * accel * 0.6f * std::max(0.0f, 1.0f + speed_ / reverseMax) * dt;
    } else {
        float d = ((driven && !broken) ? 3.0f : 9.0f) * dt;
        if (speed_ > d) speed_ -= d;
        else if (speed_ < -d) speed_ += d;
        else speed_ = 0.0f;
    }

    // Handbrake ki jagah drift logic use karo
    if (driven && !broken && in.down(BTN_LEFT) && in.down(BTN_RIGHT)) {
        float d = 22.0f * dt;
        if (speed_ > d) speed_ -= d;
        else if (speed_ < -d) speed_ += d;
        else speed_ = 0.0f;
    }
    speed_ -= speed_ * 0.25f * dt;

    // ---- Steering (tez speed par kam mudti hai) ----
    float steerLimit = maxSteer / (1.0f + std::fabs(speed_) * 0.07f);
    float targetSteer = steerIn * steerLimit;
    steer_ += (targetSteer - steer_) * (1.0f - std::exp(-10.0f * dt));

    // Left aur Right dono dabane par drift (real feel)
    bool drift = driven && in.down(BTN_LEFT) && in.down(BTN_RIGHT);

    float yawRate = -(speed_ / wheelBase) * std::tan(steer_);
    if (drift) yawRate *= 1.6f;
    yaw_ += yawRate * dt;

    // ---- Move ----
    pos_ = pos_ + forward() * (speed_ * dt);

    // ---- Collision: 3 gol (aage, beech, peeche) ----
    bool hit = false;
    const float offs[3] = {1.4f, 0.0f, -1.4f};
    for (int pass = 0; pass < 2; pass++) {
        for (int n = 0; n < 3; n++) {
            Vec3 c = pos_ + forward() * offs[n];
            Vec3 before = c;
            if (col.resolveCircle(c, 1.05f, 1.5f)) {
                hit = true;
                pos_ = pos_ + (c - before);
            }
        }
    }
    if (hit && std::fabs(speed_) > 1.0f) {
        impact_ = std::max(impact_, std::fabs(speed_));
        speed_ *= 0.4f;                                      // takraane par speed gir jaye
    }

    float lim = worldHalf - 1.5f;
    if (pos_.x < -lim || pos_.x > lim || pos_.z < -lim || pos_.z > lim) {
        pos_.x = std::max(-lim, std::min(lim, pos_.x));
        pos_.z = std::max(-lim, std::min(lim, pos_.z));
        speed_ *= 0.5f;
    }
    // Zameen ki unchai aur dhalaan ke saath upar-neeche, aage-peeche jhukna
    if (groundFn) {
        Vec3 f = forward();
        float hF = groundFn(pos_.x + f.x * 1.4f, pos_.z + f.z * 1.4f);
        float hB = groundFn(pos_.x - f.x * 1.4f, pos_.z - f.z * 1.4f);
        float k = 1.0f - std::exp(-12.0f * dt);
        pos_.y += ((hF + hB) * 0.5f - pos_.y) * k;
        pitch_ += (std::atan2(hF - hB, 2.8f) - pitch_) * k;
    }
    
    roll_ += speed_ * dt / 0.35f;
    
}

void Vehicle::draw(ShaderLib& sh, const Mat4& vp, int gen) {
        Mat4 base = Mat4::translate(pos_) * Mat4::rotateY(yaw_) * Mat4::rotateX(-pitch_);

    auto drawMesh = [&](Mesh& m, const Mat4& model) {
        sh.world.setMat4("uMVP", vp * model);
        sh.world.setMat4("uModel", model);
        m.draw(gen);
    };

    drawMesh(body_, base);

    const float wx = 0.95f, wy = 0.35f, wz = 1.3f;
    for (int sx = -1; sx <= 1; sx += 2) {
        for (int sz = -1; sz <= 1; sz += 2) {
            bool front = (sz > 0);
            Mat4 m = base * Mat4::translate(Vec3(wx * sx, wy, wz * sz))
                   * Mat4::rotateY(front ? -steer_ : 0.0f)
                   * Mat4::rotateX(roll_);
            drawMesh(wheel_, m);
        }
    }

    // Bahut chot lagi ho to dhuan
    if (hp < maxHp * 0.3f) {
        for (int k = 0; k < 3; k++) {
            float ph = std::fmod(smokeT_ * 0.8f + k * 0.33f, 1.0f);
            float sc = 0.4f + ph * 0.9f;
            Mat4 m = base * Mat4::translate(Vec3(0.25f * (k - 1), 1.0f + ph * 2.2f, 1.7f))
                   * Mat4::scale(Vec3(sc, sc, sc));
            drawMesh(smoke_, m);
        }
    }
}

// ---------------------------------------------------------------------------
// Takkar: gaadi = 3 gol (aage, beech, peeche), radius 1.05
// ---------------------------------------------------------------------------

static void bodyCircles(const Vehicle& v, Vec3 out[3]) {
    Vec3 f = v.forward();
    out[0] = v.pos() + f * 1.4f;
    out[1] = v.pos();
    out[2] = v.pos() - f * 1.4f;
}

bool Vehicle::collideWith(Vehicle& o) {
    Vec3 dd = o.pos_ - pos_;
    if (dd.x * dd.x + dd.z * dd.z > 36.0f) return false;     // 6 m se door ho to chhodo

    const float minD = 2.1f;
    bool hit = false;
    Vec3 nLast(0, 0, 0);

    for (int iter = 0; iter < 3; iter++) {
        Vec3 ca[3], cb[3];
        bodyCircles(*this, ca);
        bodyCircles(o, cb);

        float bestPen = 0.0f;
        Vec3 bestN(0, 0, 0);
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                Vec3 d = ca[i] - cb[j];
                d.y = 0.0f;
                float dist = length(d);
                float pen = minD - dist;
                if (pen > bestPen) {
                    bestPen = pen;
                    bestN = (dist > 1e-4f) ? d * (1.0f / dist) : Vec3(1, 0, 0);
                }
            }
        }
        if (bestPen <= 0.0f) break;

        hit = true;
        nLast = bestN;
        pos_ = pos_ + bestN * (bestPen * 0.5f);          // dono ko aadha-aadha alag karo
        o.pos_ = o.pos_ - bestN * (bestPen * 0.5f);
    }
    if (!hit) return false;

    // Speed badlo (barabar vazan, thoda uchhal)
    Vec3 va = forward() * speed_;
    Vec3 vb = o.forward() * o.speed_;
    float vn = dot(va - vb, nLast);
    if (vn < 0.0f) {                                      // paas aa rahe the
        impact_ = std::max(impact_, -vn);
        o.impact_ = std::max(o.impact_, -vn);
        float j = -1.3f * vn * 0.5f;
        Vec3 va2 = va + nLast * j;
        Vec3 vb2 = vb - nLast * j;
        speed_ = dot(va2, forward());
        o.speed_ = dot(vb2, o.forward());
    }
    return true;
}

bool Vehicle::pushOut(Vec3& p, float radius) const {
    Vec3 dd = p - pos_;
    if (dd.x * dd.x + dd.z * dd.z > 36.0f) return false;

    Vec3 c[3];
    bodyCircles(*this, c);
    const float minD = radius + 1.05f;
    bool moved = false;
    for (int i = 0; i < 3; i++) {
        float dx = p.x - c[i].x, dz = p.z - c[i].z;
        float d2 = dx * dx + dz * dz;
        if (d2 >= minD * minD) continue;
        moved = true;
        float d = std::sqrt(d2);
        if (d > 1e-4f) {
            float k = (minD - d) / d;
            p.x += dx * k;
            p.z += dz * k;
        } else {
            p.x += minD;
        }
    }
    return moved;
}

float Vehicle::impactOn(Vec3 p, float radius) const {
    Vec3 dd = p - pos_;
    if (dd.x * dd.x + dd.z * dd.z > 36.0f) return 0.0f;
    float sp = std::fabs(speed_);
    if (sp < 0.5f) return 0.0f;                        // khadi gaadi se kuch nahi

    Vec3 c[3];
    bodyCircles(*this, c);
    const float minD = radius + 1.05f + 0.15f;         // pushOut ke baad bhi chhoti si doori pakad lo
    for (int i = 0; i < 3; i++) {
        float dx = p.x - c[i].x, dz = p.z - c[i].z;
        if (dx * dx + dz * dz < minD * minD) return sp;
    }
    return 0.0f;
}

void Vehicle::recolor(Vec3 color) {
    body_.release();             // purane GL buffers hatao (agar bane hon)
    wheel_.release();
    smoke_.release();
    buildMeshes(color);
}

void Vehicle::damage(float d) {
    if (d <= 0.0f) return;
    hp = std::max(0.0f, hp - d);
    hurtT_ = 6.0f;
}

void Vehicle::tick(float dt) {
    if (hurtT_ > 0.0f) hurtT_ -= dt;
    smokeT_ += dt;
    if (hp <= 0.0f) {
        wreckT_ += dt;
        if (wreckT_ > 12.0f) { hp = maxHp * 0.5f; wreckT_ = 0.0f; }     // 12 second baad auto marammat
    } else {
        wreckT_ = 0.0f;
    }
}