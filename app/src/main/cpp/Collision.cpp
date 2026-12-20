#include "Collision.h"
#include <algorithm>
#include <cmath>
#include <utility>

void Collision::addBox(Vec3 base, float w, float h, float d) {
    AABB b;
    b.mn = Vec3(base.x - w * 0.5f, base.y,     base.z - d * 0.5f);
    b.mx = Vec3(base.x + w * 0.5f, base.y + h, base.z + d * 0.5f);
    boxes_.push_back(b);
}

bool Collision::resolveCircle(Vec3& p, float r, float height) const {
    bool hit = false;

    // 2 baar: kone par do boxes ek saath dhakel sakte hain
    for (int iter = 0; iter < 2; iter++) {
        for (const AABB& b : boxes_) {
            // Box ke upar ya neeche ho to takrana nahi
            if (p.y >= b.mx.y - 0.05f || p.y + height <= b.mn.y) continue;

            float cx = std::max(b.mn.x, std::min(p.x, b.mx.x));
            float cz = std::max(b.mn.z, std::min(p.z, b.mx.z));
            float dx = p.x - cx;
            float dz = p.z - cz;
            float d2 = dx * dx + dz * dz;
            if (d2 >= r * r) continue;

            hit = true;
            if (d2 > 1e-8f) {
                float d = std::sqrt(d2);
                float k = (r - d) / d;
                p.x += dx * k;
                p.z += dz * k;
            } else {
                // Center box ke andar hai: sabse paas wali side se bahar nikalo
                float l = p.x - b.mn.x, rt = b.mx.x - p.x;
                float t = p.z - b.mn.z, bt = b.mx.z - p.z;
                float m = std::min(std::min(l, rt), std::min(t, bt));
                if (m == l)       p.x = b.mn.x - r;
                else if (m == rt) p.x = b.mx.x + r;
                else if (m == t)  p.z = b.mn.z - r;
                else              p.z = b.mx.z + r;
            }
        }
    }
    return hit;
}

Vec3 Collision::clipSegment(Vec3 from, Vec3 to, float margin) const {
    Vec3 d = to - from;
    float tBest = 1.0f;

    const float o[3] = {from.x, from.y, from.z};
    const float dir[3] = {d.x, d.y, d.z};

    for (const AABB& b : boxes_) {
        // Chhoti cheezein (khambe, ped, kursi) camera ko nahi rokti
        if ((b.mx.x - b.mn.x) < 1.0f && (b.mx.z - b.mn.z) < 1.0f) continue;

        const float mn[3] = {b.mn.x - margin, b.mn.y - margin, b.mn.z - margin};
        const float mx[3] = {b.mx.x + margin, b.mx.y + margin, b.mx.z + margin};

        // Agar start pehle se box ke andar hai (jaise player deewar se chipka) to ignore
        bool startInside = true;
        for (int i = 0; i < 3; i++)
            if (o[i] < mn[i] || o[i] > mx[i]) { startInside = false; break; }
        if (startInside) continue;

        float t0 = 0.0f, t1 = tBest;
        bool hit = true;
        for (int i = 0; i < 3; i++) {
            if (std::fabs(dir[i]) < 1e-6f) {
                if (o[i] < mn[i] || o[i] > mx[i]) { hit = false; break; }
            } else {
                float ta = (mn[i] - o[i]) / dir[i];
                float tb = (mx[i] - o[i]) / dir[i];
                if (ta > tb) std::swap(ta, tb);
                if (ta > t0) t0 = ta;
                if (tb < t1) t1 = tb;
                if (t0 > t1) { hit = false; break; }
            }
        }
        if (hit && t0 < tBest) tBest = t0;
    }
    return from + d * (tBest < 0.0f ? 0.0f : tBest);
}