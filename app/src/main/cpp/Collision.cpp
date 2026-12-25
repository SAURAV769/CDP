#include "Collision.h"
#include <algorithm>
#include <cmath>
#include <utility>

void Collision::addBox(Vec3 base, float w, float h, float d) {
    AABB b;
    b.mn = Vec3(base.x - w * 0.5f, base.y,     base.z - d * 0.5f);
    b.mx = Vec3(base.x + w * 0.5f, base.y + h, base.z + d * 0.5f);
    boxes_.push_back(b);
    gridOk_ = false;
}

void Collision::buildGrid() const {
    cells_.assign(kGW * kGW, std::vector<int>());
    stamp_.assign(boxes_.size(), 0u);
    stampNow_ = 0;
    for (int i = 0; i < (int)boxes_.size(); i++) {
        const AABB& b = boxes_[i];
        int cx0 = std::max(0, std::min(kGW - 1, (int)std::floor((b.mn.x - kOrg) / kCell)));
        int cx1 = std::max(0, std::min(kGW - 1, (int)std::floor((b.mx.x - kOrg) / kCell)));
        int cz0 = std::max(0, std::min(kGW - 1, (int)std::floor((b.mn.z - kOrg) / kCell)));
        int cz1 = std::max(0, std::min(kGW - 1, (int)std::floor((b.mx.z - kOrg) / kCell)));
        for (int cz = cz0; cz <= cz1; cz++)
            for (int cx = cx0; cx <= cx1; cx++)
                cells_[cz * kGW + cx].push_back(i);
    }
    gridOk_ = true;
}

// Is dabbe (x0,z0)-(x1,z1) se milne wali har box par fn(box) chalao (ek box ek hi baar)
template <class F>
void Collision::query(float x0, float z0, float x1, float z1, F fn) const {
    if (!gridOk_) buildGrid();
    stampNow_++;
    int cx0 = std::max(0, std::min(kGW - 1, (int)std::floor((x0 - kOrg) / kCell)));
    int cx1 = std::max(0, std::min(kGW - 1, (int)std::floor((x1 - kOrg) / kCell)));
    int cz0 = std::max(0, std::min(kGW - 1, (int)std::floor((z0 - kOrg) / kCell)));
    int cz1 = std::max(0, std::min(kGW - 1, (int)std::floor((z1 - kOrg) / kCell)));
    for (int cz = cz0; cz <= cz1; cz++) {
        for (int cx = cx0; cx <= cx1; cx++) {
            for (int idx : cells_[cz * kGW + cx]) {
                if (stamp_[idx] == stampNow_) continue;
                stamp_[idx] = stampNow_;
                fn(boxes_[idx]);
            }
        }
    }
}

bool Collision::resolveCircle(Vec3& p, float r, float height) const {
    const AABB* cand[96];
    int n = 0;
    query(p.x - r - 1.0f, p.z - r - 1.0f, p.x + r + 1.0f, p.z + r + 1.0f,
          [&](const AABB& b) { if (n < 96) cand[n++] = &b; });

    bool hit = false;

    // 2 baar: kone par do boxes ek saath dhakel sakte hain
    for (int iter = 0; iter < 2; iter++) {
        for (int k = 0; k < n; k++) {
            const AABB& b = *cand[k];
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
                float kk = (r - d) / d;
                p.x += dx * kk;
                p.z += dz * kk;
            } else {
                // Center box ke andar hai: sabse paas ki side se bahar nikalo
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

    query(std::min(from.x, to.x) - margin, std::min(from.z, to.z) - margin,
          std::max(from.x, to.x) + margin, std::max(from.z, to.z) + margin,
          [&](const AABB& b) {
              // Chhoti cheezein (khambe, ped, kursi) camera ko nahi rokti
              if ((b.mx.x - b.mn.x) < 1.0f && (b.mx.z - b.mn.z) < 1.0f) return;

              const float mn[3] = {b.mn.x - margin, b.mn.y - margin, b.mn.z - margin};
              const float mx[3] = {b.mx.x + margin, b.mx.y + margin, b.mx.z + margin};

              // Agar start pehle se box ke andar hai (jaise player deewar se chipka) to ignore
              bool startInside = true;
              for (int i = 0; i < 3; i++)
                  if (o[i] < mn[i] || o[i] > mx[i]) { startInside = false; break; }
              if (startInside) return;

              float t0 = 0.0f, t1 = tBest;
              bool hitBox = true;
              for (int i = 0; i < 3; i++) {
                  if (std::fabs(dir[i]) < 1e-6f) {
                      if (o[i] < mn[i] || o[i] > mx[i]) { hitBox = false; break; }
                  } else {
                      float ta = (mn[i] - o[i]) / dir[i];
                      float tb = (mx[i] - o[i]) / dir[i];
                      if (ta > tb) std::swap(ta, tb);
                      if (ta > t0) t0 = ta;
                      if (tb < t1) t1 = tb;
                      if (t0 > t1) { hitBox = false; break; }
                  }
              }
              if (hitBox && t0 < tBest) tBest = t0;
          });
    return from + d * (tBest < 0.0f ? 0.0f : tBest);
}

bool Collision::pointInside(float x, float z, float margin) const {
    bool in = false;
    query(x - margin, z - margin, x + margin, z + margin, [&](const AABB& b) {
        if (x > b.mn.x - margin && x < b.mx.x + margin &&
            z > b.mn.z - margin && z < b.mx.z + margin) in = true;
    });
    return in;
}