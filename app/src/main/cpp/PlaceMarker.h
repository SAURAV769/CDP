#pragma once
#include <vector>
#include "Math.h"
#include "Mesh.h"
#include "Shader.h"
#include "Places.h"

// Har jagah ke darwaze par chamakti ring + patla khamba
class PlaceMarkers {
public:
    void init(const std::vector<Place>& places);     // CPU: meshes (GL ki zarurat nahi)
    void update(float dt) { time_ += dt; }

    // world.draw ke baad call karo. restore values = world ke lights wapas set karne ke liye.
    void draw(ShaderLib& shaders, const Mat4& viewProj, Vec3 camPos, int contextGeneration,
              Vec3 restoreAmbient, Vec3 restoreSun, float restoreLightCount);

private:
    struct M {
        Vec3 pos;
        float radius = 4.0f;
        Mesh ring, pillar;
    };
    std::vector<M> markers_;
    float time_ = 0.0f;
};