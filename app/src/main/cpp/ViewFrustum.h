#pragma once
#include <cmath>
#include "Math.h"

// Camera ke saamne wala hissa + camera ki aankh se guzarne wala plane (iske peeche kuch draw nahi hota).
struct ViewFrustum {
    float p[6][4];
    Vec3 plane_;                 // plane is point (camera ki aankh) se guzarta hai
    Vec3 fwdFlat_;               // camera kis taraf dekh raha hai (zameen ke plane me)
    bool half_ = false;          // true = plane ke peeche ka sab kat jaye
    float back_ = 0.0f;          // plane ke peeche itni gunjaish (meter)

    // Har frame ka asli frustum (main ne bhara). Isi ko sab draw code use karta hai.
    static inline ViewFrustum* frame_ = nullptr;

    // Asli kaam: frustum + plane
    void setReal(const Mat4& m, Vec3 planePoint, float backMargin = 0.0f) {
        build(m);
        float fx = m.m[3], fz = m.m[11];                 // camera kis taraf dekh raha hai (x, z)
        float l = std::sqrt(fx * fx + fz * fz);
        if (l > 1e-4f) {
            fwdFlat_ = Vec3(fx / l, 0.0f, fz / l);
            plane_ = planePoint;
            back_ = backMargin;
            half_ = true;
        } else {
            half_ = false;                                // seedha upar/neeche dekh raha ho
        }
    }

    // Purane sab set(...) call: argument chhodkar har frame ka asli frustum le lete hain
    void set(const Mat4& m) {
        if (adopt()) return;
        half_ = false;
        build(m);
    }
    void set(const Mat4& m, Vec3 planePoint, float backMargin = 0.0f) {
        if (adopt()) return;
        setReal(m, planePoint, backMargin);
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
        if (half_ && dot(c - plane_, fwdFlat_) < -0.3f * r - back_) return false;   // camera ke peeche
        return sphere(c, r);
    }

    // Sateek dabba test (sphere se zyada tight)
    bool box(Vec3 mn, Vec3 mx) const {
        for (int i = 0; i < 6; i++) {
            Vec3 pv(p[i][0] >= 0.0f ? mx.x : mn.x, p[i][1] >= 0.0f ? mx.y : mn.y,
                    p[i][2] >= 0.0f ? mx.z : mn.z);
            if (p[i][0] * pv.x + p[i][1] * pv.y + p[i][2] * pv.z + p[i][3] < 0.0f) return false;
        }
        if (half_) {
            Vec3 pv(fwdFlat_.x >= 0.0f ? mx.x : mn.x, 0.0f, fwdFlat_.z >= 0.0f ? mx.z : mn.z);
            if (dot(pv - plane_, fwdFlat_) < -back_) return false;                  // poora dabba peeche
        }
        return true;
    }

private:
    bool adopt() {
        if (frame_ && frame_ != this) { *this = *frame_; return true; }
        return false;
    }

    void build(const Mat4& m) {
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
};
