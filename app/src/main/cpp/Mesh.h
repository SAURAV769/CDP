#pragma once
#include <GLES3/gl3.h>
#include <vector>
#include "Math.h"

// Layout shader se match karta hai: location 0 = pos, 1 = normal, 2 = color
struct Vertex {
    float pos[3];
    float normal[3];
    float color[3];
};

// CPU par triangles jodta hai. Har face ka apna normal (flat-shaded low-poly look).
// Winding hamesha CCW (bahar se dekhne par).
class MeshBuilder {
public:
    void addTri(Vec3 a, Vec3 b, Vec3 c, Vec3 color);
    void addQuad(Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 color);   // a,b,c,d CCW

    // center = box ka beech, size = (width, height, depth)
    void addBox(Vec3 center, Vec3 size, Vec3 color);

    // Checker zameen y=0 par, [-halfSize, +halfSize] dono axis me
    void addGround(float halfSize, float tile, Vec3 colorA, Vec3 colorB);

    // baseCenter = building ke neeche ka beech (zameen par). Windows 4 taraf lagte hain.
    void addBuilding(Vec3 baseCenter, float w, float h, float d,
                     Vec3 wallColor, Vec3 roofColor, Vec3 windowColor, int seed);

    const std::vector<Vertex>& vertices() const { return v_; }
    void clear() { v_.clear(); }

private:
    void push(Vec3 p, Vec3 n, Vec3 c);
    std::vector<Vertex> v_;
};

// GPU mesh. CPU copy rakhta hai, isliye context badalne par (app background se wapas)
// draw() apne aap buffers dobara bana leta hai.
class Mesh {
public:
    void set(const MeshBuilder& b) { cpu_ = b.vertices(); gen_ = -1; }
    bool empty() const { return cpu_.empty(); }

    // contextGeneration = renderer.contextGeneration()
    void draw(int contextGeneration);

    // GL buffers hatao (sirf tab jab context zinda ho, jaise mesh badalna ho)
    void release();

private:
    void upload();

    std::vector<Vertex> cpu_;
    GLuint vao_ = 0, vbo_ = 0;
    int gen_ = -1;
};