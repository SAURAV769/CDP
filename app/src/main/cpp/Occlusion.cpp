#include "Occlusion.h"
#include <algorithm>
#include <cmath>

void OcclusionCuller::begin(const Mat4& vp, float nearZ) {
    vp_ = vp;
    near_ = nearZ;
    std::fill(depth_, depth_ + kW * kH, 0.0f);
}

bool OcclusionCuller::project(Vec3 p, float& sx, float& sy, float& invW) const {
    const float* m = vp_.m;
    float cx = m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12];
    float cy = m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13];
    float cw = m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15];
    if (cw <= near_) return false;                 // camera ke peeche ya bahut paas
    float iw = 1.0f / cw;
    sx = (cx * iw * 0.5f + 0.5f) * kW;
    sy = (0.5f - cy * iw * 0.5f) * kH;
    invW = iw;
    return true;
}

void OcclusionCuller::rasterTri(float x0, float y0, float i0, float x1, float y1, float i1,
                                float x2, float y2, float i2) {
    float area = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0);
    if (std::fabs(area) < 1e-6f) return;
    float invArea = 1.0f / area;

    int ix0 = std::max(0, (int)std::floor(std::min(x0, std::min(x1, x2))));
    int ix1 = std::min(kW - 1, (int)std::ceil(std::max(x0, std::max(x1, x2))));
    int iy0 = std::max(0, (int)std::floor(std::min(y0, std::min(y1, y2))));
    int iy1 = std::min(kH - 1, (int)std::ceil(std::max(y0, std::max(y1, y2))));

    for (int y = iy0; y <= iy1; y++) {
        float py = y + 0.5f;
        for (int x = ix0; x <= ix1; x++) {
            float px = x + 0.5f;
            float w0 = ((x1 - px) * (y2 - py) - (x2 - px) * (y1 - py)) * invArea;
            float w1 = ((x2 - px) * (y0 - py) - (x0 - px) * (y2 - py)) * invArea;
            float w2 = 1.0f - w0 - w1;
            if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;
            float iw = w0 * i0 + w1 * i1 + w2 * i2;
            float& d = depth_[y * kW + x];
            if (iw > d) d = iw;                    // sabse paas wala parda rakho
        }
    }
}

void OcclusionCuller::addOccluder(Vec3 mn, Vec3 mx) {
    float sx[8], sy[8], iw[8];
    for (int i = 0; i < 8; i++) {
        Vec3 p((i & 1) ? mx.x : mn.x, (i & 2) ? mx.y : mn.y, (i & 4) ? mx.z : mn.z);
        if (!project(p, sx[i], sy[i], iw[i])) return;     // camera ke paas/peeche: parda nahi banate (surakshit)
    }

    // Bahar ki taraf dekhne wale chaar chehre (zameen wala nahi). Corner index = x | y<<1 | z<<2
    static const int faces[5][4] = {
        {6, 7, 3, 2},      // upar
        {4, 5, 7, 6},      // +Z
        {1, 0, 2, 3},      // -Z
        {5, 1, 3, 7},      // +X
        {0, 4, 6, 2},      // -X
    };
    for (const auto& f : faces) {
        float area = (sx[f[1]] - sx[f[0]]) * (sy[f[2]] - sy[f[0]]) -
                     (sx[f[2]] - sx[f[0]]) * (sy[f[1]] - sy[f[0]]);
        if (area >= 0.0f) continue;                       // peeth wala chehra
        rasterTri(sx[f[0]], sy[f[0]], iw[f[0]], sx[f[1]], sy[f[1]], iw[f[1]], sx[f[2]], sy[f[2]], iw[f[2]]);
        rasterTri(sx[f[0]], sy[f[0]], iw[f[0]], sx[f[2]], sy[f[2]], iw[f[2]], sx[f[3]], sy[f[3]], iw[f[3]]);
    }
}

bool OcclusionCuller::isOccluded(Vec3 mn, Vec3 mx) const {
    float minX = 1e9f, maxX = -1e9f, minY = 1e9f, maxY = -1e9f, nearest = 0.0f;
    for (int i = 0; i < 8; i++) {
        Vec3 p((i & 1) ? mx.x : mn.x, (i & 2) ? mx.y : mn.y, (i & 4) ? mx.z : mn.z);
        float sx, sy, iw;
        if (!project(p, sx, sy, iw)) return false;        // camera ke andar/paas: draw karo
        minX = std::min(minX, sx);
        maxX = std::max(maxX, sx);
        minY = std::min(minY, sy);
        maxY = std::max(maxY, sy);
        nearest = std::max(nearest, iw);                  // sabse paas wala kona
    }

    // Ek pixel ka margin (aadhe dhake kinare par galat chhupana na ho)
    int x0 = (int)std::floor(minX) - 1, x1 = (int)std::ceil(maxX) + 1;
    int y0 = (int)std::floor(minY) - 1, y1 = (int)std::ceil(maxY) + 1;
    if (x1 < 0 || y1 < 0 || x0 >= kW || y0 >= kH) return false;    // screen ke bahar: frustum dekhega
    x0 = std::max(x0, 0);
    x1 = std::min(x1, kW - 1);
    y0 = std::max(y0, 0);
    y1 = std::min(y1, kH - 1);

    float need = nearest * 1.03f;                         // parda kam se kam 3% paas hona chahiye
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++)
            if (depth_[y * kW + x] <= need) return false;  // koi bhi pixel khula to dabba dikhega
    return true;
}
