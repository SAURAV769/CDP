#include "Mesh.h"
#include <algorithm>
#include <cstddef>

// ---------------------------------------------------------------------------
// MeshBuilder
// ---------------------------------------------------------------------------

void MeshBuilder::push(Vec3 p, Vec3 n, Vec3 c) {
    Vertex v;
    v.pos[0] = p.x; v.pos[1] = p.y; v.pos[2] = p.z;
    v.normal[0] = n.x; v.normal[1] = n.y; v.normal[2] = n.z;
    v.color[0] = c.x; v.color[1] = c.y; v.color[2] = c.z;
    v_.push_back(v);
}

void MeshBuilder::addTri(Vec3 a, Vec3 b, Vec3 c, Vec3 color) {
    Vec3 n = normalize(cross(b - a, c - a));
    push(a, n, color);
    push(b, n, color);
    push(c, n, color);
}

void MeshBuilder::addQuad(Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 color) {
    addTri(a, b, c, color);
    addTri(a, c, d, color);
}

void MeshBuilder::addBox(Vec3 c, Vec3 s, Vec3 col) {
    float x0 = c.x - s.x * 0.5f, x1 = c.x + s.x * 0.5f;
    float y0 = c.y - s.y * 0.5f, y1 = c.y + s.y * 0.5f;
    float z0 = c.z - s.z * 0.5f, z1 = c.z + s.z * 0.5f;

    addQuad(Vec3(x0, y1, z1), Vec3(x1, y1, z1), Vec3(x1, y1, z0), Vec3(x0, y1, z0), col);  // top
    addQuad(Vec3(x0, y0, z0), Vec3(x1, y0, z0), Vec3(x1, y0, z1), Vec3(x0, y0, z1), col);  // bottom
    addQuad(Vec3(x0, y0, z1), Vec3(x1, y0, z1), Vec3(x1, y1, z1), Vec3(x0, y1, z1), col);  // +Z
    addQuad(Vec3(x1, y0, z0), Vec3(x0, y0, z0), Vec3(x0, y1, z0), Vec3(x1, y1, z0), col);  // -Z
    addQuad(Vec3(x1, y0, z1), Vec3(x1, y0, z0), Vec3(x1, y1, z0), Vec3(x1, y1, z1), col);  // +X
    addQuad(Vec3(x0, y0, z0), Vec3(x0, y0, z1), Vec3(x0, y1, z1), Vec3(x0, y1, z0), col);  // -X
}

void MeshBuilder::addGround(float halfSize, float tile, Vec3 colA, Vec3 colB) {
    int n = (int)((halfSize * 2.0f) / tile);
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            float x0 = -halfSize + i * tile, x1 = x0 + tile;
            float z0 = -halfSize + j * tile, z1 = z0 + tile;
            Vec3 col = ((i + j) & 1) ? colA : colB;
            addQuad(Vec3(x0, 0, z1), Vec3(x1, 0, z1), Vec3(x1, 0, z0), Vec3(x0, 0, z0), col);
        }
    }
}

// Kuch windows band (dark), baaki roshan, taaki raat ka sheher jaisa lage
static Vec3 windowTint(Vec3 lit, int seed, int i, int j, int face) {
    unsigned h = (unsigned)(i * 7 + j * 13 + seed * 31 + face * 17) % 5u;
    if (h == 0) return Vec3(0.10f, 0.10f, 0.18f);
    if (h == 1) return lit * 0.6f;
    return lit;
}

void MeshBuilder::addBuilding(Vec3 b, float w, float h, float d,
                              Vec3 wall, Vec3 roof, Vec3 win, int seed) {
    addBox(Vec3(b.x, b.y + h * 0.5f, b.z), Vec3(w, h, d), wall);
    addBox(Vec3(b.x, b.y + h + 0.15f, b.z), Vec3(w + 0.4f, 0.3f, d + 0.4f), roof);

    const float e = 0.03f;   // windows thode bahar, z-fighting se bachne ke liye
    const float hw = w * 0.5f, hd = d * 0.5f;
    int rows = std::max(1, (int)(h / 3.5f));
    int colsX = std::max(1, (int)(w / 2.5f));
    int colsZ = std::max(1, (int)(d / 2.5f));

    for (int j = 0; j < rows; j++) {
        float y = b.y + (j + 0.5f) * h / rows;
        float wh = std::min(1.4f, h / rows * 0.5f);

        for (int i = 0; i < colsX; i++) {
            float x = b.x - hw + (i + 0.5f) * w / colsX;
            float ww = std::min(1.2f, w / colsX * 0.5f);
            float zf = b.z + hd + e, zb = b.z - hd - e;

            addQuad(Vec3(x - ww / 2, y - wh / 2, zf), Vec3(x + ww / 2, y - wh / 2, zf),
                    Vec3(x + ww / 2, y + wh / 2, zf), Vec3(x - ww / 2, y + wh / 2, zf),
                    windowTint(win, seed, i, j, 0));
            addQuad(Vec3(x + ww / 2, y - wh / 2, zb), Vec3(x - ww / 2, y - wh / 2, zb),
                    Vec3(x - ww / 2, y + wh / 2, zb), Vec3(x + ww / 2, y + wh / 2, zb),
                    windowTint(win, seed, i, j, 1));
        }

        for (int k = 0; k < colsZ; k++) {
            float z = b.z - hd + (k + 0.5f) * d / colsZ;
            float ww = std::min(1.2f, d / colsZ * 0.5f);
            float xr = b.x + hw + e, xl = b.x - hw - e;

            addQuad(Vec3(xr, y - wh / 2, z + ww / 2), Vec3(xr, y - wh / 2, z - ww / 2),
                    Vec3(xr, y + wh / 2, z - ww / 2), Vec3(xr, y + wh / 2, z + ww / 2),
                    windowTint(win, seed, k, j, 2));
            addQuad(Vec3(xl, y - wh / 2, z - ww / 2), Vec3(xl, y - wh / 2, z + ww / 2),
                    Vec3(xl, y + wh / 2, z + ww / 2), Vec3(xl, y + wh / 2, z - ww / 2),
                    windowTint(win, seed, k, j, 3));
        }
    }
}

// ---------------------------------------------------------------------------
// Mesh
// ---------------------------------------------------------------------------

void Mesh::upload() {
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(cpu_.size() * sizeof(Vertex)),
                 cpu_.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, pos));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, color));

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Mesh::draw(int contextGeneration) {
    if (cpu_.empty()) return;
    if (contextGeneration != gen_) {
        upload();                  // pehli baar, ya context naya ban gaya
        gen_ = contextGeneration;
    }
    glBindVertexArray(vao_);
    glDrawArrays(GL_TRIANGLES, 0, (GLsizei)cpu_.size());
    glBindVertexArray(0);
}

void Mesh::release() {
    if (vao_) glDeleteVertexArrays(1, &vao_);
    if (vbo_) glDeleteBuffers(1, &vbo_);
    vao_ = vbo_ = 0;
    gen_ = -1;
}