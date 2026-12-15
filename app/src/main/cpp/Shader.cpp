#include "Shader.h"
#include "Log.h"

// ---------------------------------------------------------------------------
// GLSL sources
// ---------------------------------------------------------------------------

// World: per-vertex color + normal, flat-shaded low-poly look, fog.
static const char* kWorldVS = R"GLSL(#version 300 es
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec3 aColor;

uniform mat4 uMVP;
uniform mat4 uModel;
uniform vec3 uCamPos;

out vec3 vColor;
out vec3 vNormal;
out float vDist;
out vec3 vWorld;

void main() {
    vec4 wp = uModel * vec4(aPos, 1.0);
    vNormal = mat3(uModel) * aNormal;   // uniform scale maan kar
    vColor  = aColor;
    vWorld  = wp.xyz;
    vDist   = length(wp.xyz - uCamPos);
    gl_Position = uMVP * vec4(aPos, 1.0);
}
)GLSL";

static const char* kWorldFS = R"GLSL(#version 300 es
precision highp float;

in vec3 vColor;
in vec3 vNormal;
in float vDist;
in vec3 vWorld;

uniform vec3 uSunDir;     // suraj ki taraf ka direction
uniform vec3 uSunColor;
uniform vec3 uAmbient;
uniform vec3 uFogColor;
uniform float uFogStart;
uniform float uFogEnd;

// Street lights (raat ko): paas ke 6 asli point lights
uniform vec3 uLPos[6];
uniform vec3 uLCol;
uniform float uLCount;
uniform float uLRange;

out vec4 outColor;

void main() {
    vec3 n = normalize(vNormal);
    float d = max(dot(n, normalize(uSunDir)), 0.0);
    vec3 light = uAmbient + uSunColor * d;

    for (int i = 0; i < 6; i++) {
        if (float(i) >= uLCount) break;
        vec3 L = uLPos[i] - vWorld;
        float dist = length(L);
        float att = clamp(1.0 - dist / uLRange, 0.0, 1.0);
        att *= att;
        float ndl = max(dot(n, L / max(dist, 0.001)), 0.0);
        light += uLCol * (att * ndl);
    }

    vec3 lit = vColor * light;
    float f = clamp((uFogEnd - vDist) / (uFogEnd - uFogStart), 0.0, 1.0);
    outColor = vec4(mix(uFogColor, lit, f), 1.0);
}
)GLSL";

// Sky: bina vertex buffer ke ek bada triangle (gl_VertexID se)
static const char* kSkyVS = R"GLSL(#version 300 es
out float vY;
void main() {
    vec2 p = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));
    vY = p.y;                                   // screen ke neeche 0, upar 1
    gl_Position = vec4(p * 2.0 - 1.0, 1.0, 1.0);
}
)GLSL";

static const char* kSkyFS = R"GLSL(#version 300 es
precision mediump float;
in float vY;
uniform vec3 uTop;
uniform vec3 uHorizon;
out vec4 outColor;
void main() {
    float t = smoothstep(0.25, 1.0, vY);
    outColor = vec4(mix(uHorizon, uTop, t), 1.0);
}
)GLSL";

// Sun/Moon: camera ke saamne ek billboard, additive chamak
static const char* kSunVS = R"GLSL(#version 300 es
uniform mat4 uVP;
uniform vec3 uCenter;
uniform vec3 uRight;
uniform vec3 uUp;
uniform float uSize;
out vec2 vUV;
void main() {
    vec2 c = vec2(float(((gl_VertexID & 1) << 1) - 1),
                  float((((gl_VertexID >> 1) & 1) << 1) - 1));
    vUV = c;
    vec3 p = uCenter + (uRight * c.x + uUp * c.y) * uSize;
    vec4 clip = uVP * vec4(p, 1.0);
    clip.z = clip.w * 0.9999;          // hamesha sabse door (far plane se kat na jaye)
    gl_Position = clip;
}
)GLSL";

static const char* kSunFS = R"GLSL(#version 300 es
precision mediump float;
in vec2 vUV;
uniform vec3 uColor;
uniform float uCore;    // gol disc ka radius
uniform float uGlow;    // chamak (halo) ki taqat
out vec4 outColor;
void main() {
    float d = length(vUV);
    float disc = 1.0 - smoothstep(uCore * 0.9, uCore, d);
    float halo = exp(-d * 3.4) * uGlow * (1.0 - smoothstep(0.7, 1.0, d));
    float a = clamp(disc + halo, 0.0, 1.0);
    vec3 col = mix(uColor, vec3(1.0), disc * 0.6);     // beech me safed-garam
    outColor = vec4(col, a);
}
)GLSL";

// ---------------------------------------------------------------------------
// Shader
// ---------------------------------------------------------------------------

static GLuint compileStage(GLenum type, const char* src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);

    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char buf[1024];
        glGetShaderInfoLog(s, sizeof(buf), nullptr, buf);
        LOGE("Shader compile error (%s): %s", type == GL_VERTEX_SHADER ? "vertex" : "fragment", buf);
        glDeleteShader(s);
        return 0;
    }
    return s;
}

bool Shader::build(const char* vertexSrc, const char* fragmentSrc) {
    cache_.clear();
    prog_ = 0;

    GLuint vs = compileStage(GL_VERTEX_SHADER, vertexSrc);
    GLuint fs = compileStage(GL_FRAGMENT_SHADER, fragmentSrc);
    if (!vs || !fs) {
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
        return false;
    }

    GLuint p = glCreateProgram();
    glAttachShader(p, vs);
    glAttachShader(p, fs);
    glLinkProgram(p);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char buf[1024];
        glGetProgramInfoLog(p, sizeof(buf), nullptr, buf);
        LOGE("Shader link error: %s", buf);
        glDeleteProgram(p);
        return false;
    }

    prog_ = p;
    return true;
}

GLint Shader::loc(const char* name) {
    auto it = cache_.find(name);
    if (it != cache_.end()) return it->second;
    GLint l = glGetUniformLocation(prog_, name);
    cache_[name] = l;   // -1 bhi cache hota hai, warna har frame lookup hota
    return l;
}

void Shader::setMat4(const char* name, const Mat4& m) {
    glUniformMatrix4fv(loc(name), 1, GL_FALSE, m.m);
}

void Shader::setVec3(const char* name, Vec3 v) {
    glUniform3f(loc(name), v.x, v.y, v.z);
}

void Shader::setFloat(const char* name, float f) {
    glUniform1f(loc(name), f);
}

// ---------------------------------------------------------------------------
// ShaderLib
// ---------------------------------------------------------------------------

bool ShaderLib::ensure(int contextGeneration) {
    if (contextGeneration == generation_) return ok_;

    generation_ = contextGeneration;
        world.reset();
    sky.reset();
    sun.reset();

    ok_ = world.build(kWorldVS, kWorldFS) && sky.build(kSkyVS, kSkyFS) &&
          sun.build(kSunVS, kSunFS);
          
    LOGI("Shaders %s (context #%d)", ok_ ? "ready" : "FAILED", contextGeneration);
    return ok_;
}

void ShaderLib::drawSky(Vec3 topColor, Vec3 horizonColor) {
    sky.use();
    sky.setVec3("uTop", topColor);
    sky.setVec3("uHorizon", horizonColor);

    glDisable(GL_DEPTH_TEST);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glEnable(GL_DEPTH_TEST);
}


void ShaderLib::drawSun(const Mat4& vp, Vec3 camEye, Vec3 dir, Vec3 color,
                        float size, float core, float glow) {
    Vec3 up0 = (std::fabs(dir.y) > 0.95f) ? Vec3(1.0f, 0.0f, 0.0f) : Vec3(0.0f, 1.0f, 0.0f);
    Vec3 right = normalize(cross(up0, dir));
    Vec3 up = cross(dir, right);

    sun.use();
    sun.setMat4("uVP", vp);
    sun.setVec3("uCenter", camEye + dir * 100.0f);
    sun.setVec3("uRight", right);
    sun.setVec3("uUp", up);
    sun.setFloat("uSize", size);
    sun.setVec3("uColor", color);
    sun.setFloat("uCore", core);
    sun.setFloat("uGlow", glow);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);               // chamak jud jaye
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glDisable(GL_BLEND);
    glEnable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
}
