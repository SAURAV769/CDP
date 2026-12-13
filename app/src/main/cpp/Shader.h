#pragma once
#include <GLES3/gl3.h>
#include <string>
#include <unordered_map>
#include "Math.h"

class Shader {
public:
    bool build(const char* vertexSrc, const char* fragmentSrc);
    void reset() { prog_ = 0; cache_.clear(); }   // context khatam hone par (GL object khud mar chuka hota hai)

    void use() const { glUseProgram(prog_); }
    GLuint id() const { return prog_; }

    // Ye setters tabhi kaam karte hain jab pehle use() call ho chuka ho
    void setMat4(const char* name, const Mat4& m);
    void setVec3(const char* name, Vec3 v);
    void setFloat(const char* name, float f);

private:
    GLint loc(const char* name);
    GLuint prog_ = 0;
    std::unordered_map<std::string, GLint> cache_;
};

// Game ke saare shaders ek jagah. Context badalne par apne aap dobara ban jate hain.
class ShaderLib {
public:
    Shader world;   // flat color + sun light + fog (meshes ke liye)
    Shader sky;     // sunset gradient background

    // Har frame draw se pehle call karo: renderer.contextGeneration() do.
    // false aaye to shaders ban hi nahi paye, draw mat karo.
    bool ensure(int contextGeneration);

    // Poori screen par gradient. Depth ko chhedta nahi. Mesh draw karne se PEHLE call karo.
    void drawSky(Vec3 topColor, Vec3 horizonColor);

private:
    int generation_ = -1;
    bool ok_ = false;
};