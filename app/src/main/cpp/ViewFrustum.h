#pragma once
#include <cmath>
#include "Math.h"

// Camera ke saamne wala hissa. Mat4 = camera.viewProj(aspect).
struct ViewFrustum {
    float p[6][4];

    void set(const Mat4& m) {
        int n = 0;
        for (int i = 0; i < 3; i++) {
            for (int s = -1; s <= 1; s += 2) {
                float a = m.m[0 * 4 + 3] + s * m.m[0 * 4 + i];
                float b = m.m[1 * 4 + 3] + s * m.m[1 * 4 + i];
                float c = m.m[2 * 4 + 3] + s * m.m[2 * 4 + i];
                float d = m.m[3 * 4 + 3] + s * m.m[3 * 4 + i];
                float l = std::sqrt(a * a + b * b + c * c);
                if (l > 1e-6f) { a /= l; b /= l; c /= l; d /= l; }
                p[n][0] = a; p[n][1] = b; p[n][2] = c; p[n][3] = d;
                n++;
            }
        }
    }

    bool sphere(Vec3 c, float r) const {
        for (int i = 0; i < 6; i++) {
            if (p[i][0] * c.x + p[i][1] * c.y + p[i][2] * c.z + p[i][3] < -r) return false;
        }
        return true;
    }

    // Camera ke saamne HAI aur maxDist ke andar hai?
    bool visible(Vec3 c, float r, Vec3 cam, float maxDist) const {
        Vec3 d = c - cam;
        if (length(d) - r > maxDist) return false;
        return sphere(c, r);
    }
};