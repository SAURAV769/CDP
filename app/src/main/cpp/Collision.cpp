#include "Collision.h"
#include <algorithm>
#include <cmath>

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