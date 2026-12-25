#pragma once
#include "Math.h"
#include "Mesh.h"
#include "Shader.h"
#include "World.h"
#include <functional>

class TrafficSignals {
public:
    void init();                                 // CPU: meshes (GL ki zarurat nahi)
    void update(float dt) { time_ += dt; }

    // axis 0 = Z ki disha me chalne wali gaadiyan (dir 0, 2), axis 1 = X ki disha (dir 1, 3)
    // return: 0 hara, 1 peela, 2 laal
    int state(int ix, int iz, int axis) const;

    // world.draw ke baad call karo. restore values = world ke lights wapas set karne ke liye.
    void draw(ShaderLib& shaders, const Mat4& viewProj, Vec3 camPos, int contextGeneration,
              Vec3 restoreAmbient, Vec3 restoreSun, float restoreLightCount);
    std::function<bool(Vec3, Vec3)> occluded;     // dabba imaarat ke peeche chhupa hai? (World ne bhara)

private:
    void phase(int ix, int iz, int& zs, int& xs) const;

    // Har chaurahe ki har taraf (arm 0..3 = aati gaadi ki disha +Z, +X, -Z, -X):
    // arm[a] = us taraf sadak hai? ; mir[a] = khambe ka kona (-1 nahi, 0 seedha, 1 ulta)
    struct Inter {
        bool arm[4];
        int mir[4];
    };

    float time_ = 0.0f;
    Inter inter_[World::kBlocks + 1][World::kBlocks + 1];
    Mesh pole_[4][2];        // khamba + stop-line: [arm][ulta kona?]
    Mesh lamp_[4][2][3];     // batti: [arm][ulta kona?][hara/peela/laal]
};