#include "PlaceMarker.h"
#include "ViewFrustum.h"
#include <cmath>
#include <utility>

void PlaceMarkers::init(const std::vector<Place>& places) {
    markers_.clear();
    markers_.reserve(places.size());

    for (const Place& pl : places) {
        char icon;
        Vec3 col;
        placeStyle(pl.name, icon, col);

        M m;
        m.pos = pl.pos;
        m.radius = pl.radius;

        MeshBuilder r;                                  // ring (unit radius, draw me scale hota hai)
        const int seg = 20;
        const float in = 0.90f, out = 1.0f;
        for (int i = 0; i < seg; i++) {
            float a0 = i * 6.2831853f / seg, a1 = (i + 1) * 6.2831853f / seg;
            Vec3 A(in * std::cos(a0), 0, in * std::sin(a0));
            Vec3 B(out * std::cos(a0), 0, out * std::sin(a0));
            Vec3 C(out * std::cos(a1), 0, out * std::sin(a1));
            Vec3 D(in * std::cos(a1), 0, in * std::sin(a1));
            r.addQuad(A, B, C, D, col);
            r.addQuad(D, C, B, A, col);                 // dono winding: jo upar dikhe wahi bachta hai
        }
        m.ring.set(r);

        MeshBuilder p;                                  // patla khamba
        p.addBox(Vec3(0, 3.0f, 0), Vec3(0.25f, 6.0f, 0.25f), col);
        p.addBox(Vec3(0, 6.3f, 0), Vec3(0.7f, 0.7f, 0.7f), col);    // upar ek chhota heera
        m.pillar.set(p);

        markers_.push_back(std::move(m));
    }
}

void PlaceMarkers::draw(ShaderLib& sh, const Mat4& vp, Vec3 camPos, int gen,
                        Vec3 restoreAmbient, Vec3 restoreSun, float restoreLightCount) {
    ViewFrustum fr;
    fr.set(vp);

    Shader& s = sh.world;
    s.use();

    // Apna rang (suraj ki roshni se nahi), taaki raat me bhi dikhe
    s.setVec3("uAmbient", Vec3(1.0f, 1.0f, 1.0f));
    s.setVec3("uSunColor", Vec3(0.0f, 0.0f, 0.0f));
    s.setFloat("uLCount", 0.0f);

    for (M& m : markers_) {
        if (!fr.visible(m.pos + Vec3(0.0f, 3.0f, 0.0f), m.radius + 4.0f, camPos, 85.0f)) continue;

        float pulse = 1.0f + 0.06f * std::sin(time_ * 3.0f + m.pos.x);
        Mat4 mr = Mat4::translate(Vec3(m.pos.x, m.pos.y + 0.22f, m.pos.z))
                * Mat4::scale(Vec3(m.radius * pulse, 1.0f, m.radius * pulse));
        s.setMat4("uMVP", vp * mr);
        s.setMat4("uModel", mr);
        m.ring.draw(gen);

        Mat4 mp = Mat4::translate(Vec3(m.pos.x, m.pos.y, m.pos.z)) * Mat4::rotateY(time_ * 1.5f);
        s.setMat4("uMVP", vp * mp);
        s.setMat4("uModel", mp);
        m.pillar.draw(gen);
    }

    s.setVec3("uAmbient", restoreAmbient);
    s.setVec3("uSunColor", restoreSun);
    s.setFloat("uLCount", restoreLightCount);
}