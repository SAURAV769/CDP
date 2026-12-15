#pragma once
#include <vector>
#include "Math.h"
#include "Mesh.h"
#include "Shader.h"
#include "Camera.h"
#include "Collision.h"

class World {
public:
    // Layout: kBlocks x kBlocks blocks, beech me sadkein
    static constexpr int   kBlocks = 6;
    static constexpr float kBlock  = 36.0f;     // ek block ki chaudai (meter)
    static constexpr float kRoad   = 12.0f;     // sadak ki chaudai
    static constexpr float kPitch  = kBlock + kRoad;
    static constexpr float kHalf   = kBlocks * kPitch * 0.5f + kRoad * 0.5f;   // = 150
    static constexpr float kLandHalf = 300.0f;   // shehar + charon taraf zameen (chalne ka poora area)
    // Sirf CPU par meshes + collision banata hai (GL ki zarurat nahi)
    void init();
    void update(float dt);

    // Pehle shaders.ensure(...) true hona chahiye. Ye sky + shehar draw karta hai,
    // aur shaders.world ko lights ke saath use() me chhod deta hai (Player.draw ke liye).
    void draw(ShaderLib& shaders, const Camera& cam, float aspect, int contextGeneration);

    Collision& collision() { return col_; }
    const Collision& collision() const { return col_; }

    float halfSize() const { return kLandHalf; }
    float hours() const { return hours_; }          // 0..24
        float nightFactor() const;                 // 0 = din, 1 = raat (batti jalne ke liye)
    Vec3 lastAmbient() const { return lastAmbient_; }
    Vec3 lastSunColor() const { return lastSun_; }
    
    void setHours(float h);

    // ---- Tuning ----
    float dayLengthSec = 480.0f;   // poora din-raat itne real seconds me
    bool paused = false;
    float fogStart = 50.0f;
    float fogEnd = 170.0f;

private:
    struct Chunk {
        Mesh mesh;
        Vec3 center;
        float radius = 48.0f;
    };

    void buildBase();
    void buildBlock(int i, int j);
        void buildLand();

    Mesh base_;                  // sadkein + samundar (hamesha draw)
    std::vector<Chunk> chunks_;  // har block alag
    Collision col_;
    float hours_ = 17.6f;        // sunset se shuru
    bool inited_ = false;
        Vec3 lastAmbient_, lastSun_;
};