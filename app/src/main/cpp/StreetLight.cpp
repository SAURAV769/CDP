#include "StreetLight.h"
#include "World.h"
#include "ViewFrustum.h"
#include <algorithm>
#include <cmath>

static const float HALF_PI = 1.5707963f;

static float blockCenter(int i) { return (i - (World::kBlocks - 1) * 0.5f) * World::kPitch; }


Vec3 StreetLights::headPos(const Light& L) {
    return Vec3(L.pos.x + std::sin(L.armYaw) * 1.9f, 6.2f, L.pos.z + std::cos(L.armYaw) * 1.9f);
}

void StreetLights::init() {
    const Vec3 metal(0.22f, 0.23f, 0.27f);

    // Khamba: aadhaar + danda + arm + dhundhla (bujha) lamp. Arm local +Z ki taraf.
    MeshBuilder pm;
    pm.addBox(Vec3(0, 0.15f, 0), Vec3(0.5f, 0.3f, 0.5f), metal);
    pm.addBox(Vec3(0, 3.25f, 0), Vec3(0.2f, 6.5f, 0.2f), metal);
    pm.addBox(Vec3(0, 6.4f, 1.0f), Vec3(0.12f, 0.12f, 2.1f), metal);
    pm.addBox(Vec3(0, 6.36f, 1.9f), Vec3(0.42f, 0.14f, 0.8f), Vec3(0.55f, 0.56f, 0.60f));
    pole_.set(pm);

    // Chamak: sirf lamp ke neeche roshan plate (raat ko). Zameen ka peela patch hata diya.
    MeshBuilder gm;
    gm.addBox(Vec3(0, 6.265f, 1.9f), Vec3(0.40f, 0.05f, 0.76f), Vec3(1.0f, 0.92f, 0.60f));
    glow_.set(gm);

    // Khambon ki jagah: har block ke 4 kinare ke beech (door door, ~48 m par)
    lights_.clear();
    const float h = World::kBlock * 0.5f - 1.4f;
    const float dirs[4][2] = { {0, 1}, {0, -1}, {1, 0}, {-1, 0} };
    for (int i = 0; i < World::kBlocks; i++) {
        for (int j = 0; j < World::kBlocks; j++) {
            float cx = blockCenter(i), cz = blockCenter(j);
            for (int d = 0; d < 4; d++) {
                Light L;
                L.pos = Vec3(cx + dirs[d][0] * h, 0.0f, cz + dirs[d][1] * h);
                L.armYaw = std::atan2(dirs[d][0], dirs[d][1]);     // sadak ki taraf
                lights_.push_back(L);
            }
        }
    }
}

void StreetLights::update(float dt, Vec3 camPos) {
    for (Light& L : lights_) {
        if (L.state == 1) {
            L.angVel += (4.0f + 10.0f * std::sin(L.angle)) * dt;
            L.angle += L.angVel * dt;
            if (L.angle >= HALF_PI) {
                L.angle = HALF_PI;
                if (L.angVel > 1.5f) {
                    L.angVel = -L.angVel * 0.18f;      // zameen se ek baar uchhalta hai
                } else {
                    L.angVel = 0.0f;
                    L.state = 2;
                    L.fallenTime = 0.0f;
                }
            }
        } else if (L.state == 2) {
            L.fallenTime += dt;
            if (L.fallenTime > 90.0f) {
                Vec3 d = L.pos - camPos;
                if (length(d) > 70.0f) {               // door ho to chupke se wapas khada
                    L.state = 0;
                    L.angle = 0.0f;
                    L.angVel = 0.0f;
                }
            }
        }
    }
}

void StreetLights::collideWith(const Vehicle& v) {
    float sp = v.speed();
    if (std::fabs(sp) < 0.3f) return;                   // khadi gaadi se kuch nahi

    Vec3 f = v.forward();
    Vec3 c[3] = { v.pos() + f * 1.4f, v.pos(), v.pos() - f * 1.4f };

    for (Light& L : lights_) {
        if (L.state != 0) continue;
        Vec3 dd = L.pos - v.pos();
        if (dd.x * dd.x + dd.z * dd.z > 36.0f) continue;

        for (int k = 0; k < 3; k++) {
            Vec3 d = L.pos - c[k];
            d.y = 0.0f;
            float dist = length(d);
            if (dist >= 1.25f) continue;                // gaadi 1.05 + khamba 0.2

            Vec3 away = (dist > 1e-3f) ? d * (1.0f / dist) : f;
            Vec3 dir = normalize(away * 0.6f + f * (sp > 0.0f ? 1.0f : -1.0f));
            L.fallYaw = std::atan2(dir.x, dir.z);
            L.state = 1;
            L.angle = 0.0f;
            L.angVel = std::min(4.0f, 0.6f + 0.12f * std::fabs(sp));
            break;
        }
    }
}

bool StreetLights::pushOut(Vec3& p, float radius) const {
    bool moved = false;
    const float minD = radius + 0.2f;
    for (const Light& L : lights_) {
        if (L.state != 0) continue;
        float dx = p.x - L.pos.x, dz = p.z - L.pos.z;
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

// ---------------------------------------------------------------------------
// Asli roshni: focus ke sabse paas ke jalte (khade) 6 khambe shader ko do
// ---------------------------------------------------------------------------

void StreetLights::apply(ShaderLib& sh, Vec3 focus, float night) {
    Shader& s = sh.world;
    s.use();

    const int MAXL = 6;
    int idx[MAXL];
    float dist2[MAXL];
    int n = 0;

    if (night > 0.01f) {
        for (int i = 0; i < (int)lights_.size(); i++) {
            const Light& L = lights_[i];
            if (L.state != 0) continue;                 // gire hue khambe ki roshni nahi
            Vec3 hp = headPos(L);
            float dx = hp.x - focus.x, dz = hp.z - focus.z;
            float d2 = dx * dx + dz * dz;
            if (d2 > 60.0f * 60.0f) continue;

            int k;
            if (n == MAXL) {
                if (d2 >= dist2[MAXL - 1]) continue;
                k = MAXL - 1;
            } else {
                k = n;
                n++;
            }
            while (k > 0 && dist2[k - 1] > d2) {        // paas wale pehle
                dist2[k] = dist2[k - 1];
                idx[k] = idx[k - 1];
                k--;
            }
            dist2[k] = d2;
            idx[k] = i;
        }
    }

    static const char* names[6] = {
        "uLPos[0]", "uLPos[1]", "uLPos[2]", "uLPos[3]", "uLPos[4]", "uLPos[5]"
    };
    for (int j = 0; j < MAXL; j++) {
        Vec3 p = (j < n) ? headPos(lights_[idx[j]]) : Vec3(0.0f, -1000.0f, 0.0f);
        s.setVec3(names[j], p);
    }

    s.setVec3("uLCol", Vec3(1.0f, 0.82f, 0.50f) * (intensity * night));   // garam peeli roshni
    s.setFloat("uLCount", (float)n);
    s.setFloat("uLRange", range);
    activeCount_ = n;
}

// ---------------------------------------------------------------------------
// Draw
// ---------------------------------------------------------------------------

static Mat4 modelOf(Vec3 pos, float armYaw, int state, float angle, float fallYaw) {
    if (state == 0) return Mat4::translate(pos) * Mat4::rotateY(armYaw);
    return Mat4::translate(pos + Vec3(0.0f, 0.1f * (angle / HALF_PI), 0.0f))
         * Mat4::rotateY(fallYaw) * Mat4::rotateX(angle) * Mat4::rotateY(armYaw - fallYaw);
}

void StreetLights::draw(ShaderLib& sh, const Mat4& vp, Vec3 camPos, Vec3 camFwd, int gen,
                        float night, Vec3 restoreAmbient, Vec3 restoreSun) {
    Shader& s = sh.world;
    s.use();

    ViewFrustum fr;
    fr.set(vp);

    // 1) Khambe
    for (const Light& L : lights_) {
        if (!fr.visible(L.pos + Vec3(0.0f, 3.0f, 0.0f), 7.0f, camPos, 95.0f)) continue;
        if (occluded && occluded(L.pos + Vec3(-2.2f, 0.0f, -2.2f), L.pos + Vec3(2.2f, 7.0f, 2.2f))) continue;
        Mat4 m = modelOf(L.pos, L.armYaw, L.state, L.angle, L.fallYaw);
        s.setMat4("uMVP", vp * m);
        s.setMat4("uModel", m);
        pole_.draw(gen);
    }

    // 2) Raat ko lamp ki chamakti plate (sirf khade khambe)
    if (night > 0.01f) {
        s.setVec3("uAmbient", Vec3(night, night, night));    // plate ka apna rang
        s.setVec3("uSunColor", Vec3(0.0f, 0.0f, 0.0f));
        s.setFloat("uLCount", 0.0f);                          // plate par point light na jode
        for (const Light& L : lights_) {
            if (L.state != 0) continue;
            if (!fr.visible(L.pos + Vec3(0.0f, 3.0f, 0.0f), 7.0f, camPos, 110.0f)) continue;
            if (occluded && occluded(L.pos + Vec3(-2.2f, 0.0f, -2.2f), L.pos + Vec3(2.2f, 7.0f, 2.2f))) continue;
            Mat4 m = Mat4::translate(L.pos) * Mat4::rotateY(L.armYaw);
            s.setMat4("uMVP", vp * m);
            s.setMat4("uModel", m);
            glow_.draw(gen);
        }
        s.setVec3("uAmbient", restoreAmbient);                // baaki cheezon ke liye wapas
        s.setVec3("uSunColor", restoreSun);
        s.setFloat("uLCount", (float)activeCount_);
    }
}