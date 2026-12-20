#pragma once
#include <vector>
#include "Math.h"
#include "Mesh.h"
#include "Shader.h"
#include "Camera.h"
#include "Collision.h"
#include "Places.h"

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
    const std::vector<Place>& places() const { return places_; }
    const std::vector<StaffSpec>& staff() const { return staff_; }
    Collision& collision() { return col_; }
    const Collision& collision() const { return col_; }

    float halfSize() const { return kLandHalf; }
    float hours() const { return hours_; }          // 0..24
    // Zameen ki unchai: city ke andar 0, bahar halki dhalaan
    float groundHeight(float x, float z) const;
    // Imaarat ke liye samtal jagah: flatR tak bilkul samtal, flatR se blendR tak dheere dhalaan
    void addPad(float x, float z, float flatR, float blendR);
    // Bahar ki sadak: alongX = true to X ki disha me (z = c), warna Z ki disha me (x = c)
    void addRoad(bool alongX, float c, float t0, float t1, float joinT);   // joinT = city se judne wala sira

    // Jagahon ke naam (step 3 me imaarat yahin banegi)
    static Vec3 gunStore2Pos() { return Vec3(-228.0f, 0.0f, 48.0f); }
    static Vec3 homePos() { return Vec3(228.0f, 0.0f, 96.0f); }
           
    float nightFactor() const;                 // 0 = din, 1 = raat (batti jalne ke liye)
    Vec3 lastAmbient() const { return lastAmbient_; }
    Vec3 lastSunColor() const { return lastSun_; }
    
    void setHours(float h);

    // ---- Tuning ----
    float dayLengthSec = 480.0f;   // poora din-raat itne real seconds me
    bool paused = false;
    
    float drawDistance = 190.0f;   // isse door ke block draw hi nahi hote (FPS ke liye)
    float fogStart = 150.0f;       // fog sirf aakhri hisse me, taaki kata hua hissa dikhe nahi
    float fogEnd = 190.0f;

private:
    struct Chunk {
        Mesh mesh;
        Mesh indoor;                // andar ki cheezein (ghar ke liye), andar ki roshni me draw hoti hain
        bool hasIndoor = false;
        Vec3 center;
        float radius = 48.0f;
    };

    void buildBase();
    void buildBlock(int i, int j);
    void buildLand();
    float terrainBase(float x, float z) const;      // pads ke bina
    bool insidePad(float x, float z, float margin) const;

    struct Pad { float x, z, r0, r1, h; };
    std::vector<Pad> pads_;
    struct Road { bool alongX; float c, t0, t1, halfW, joinT; };
    std::vector<Road> roads_;
    void buildRoads();      void buildSites();                     // city ke bahar ki jagahein (pad par)
    float heightRaw(float x, float z) const;        // zameen + sadak + pad (sadak ki lift ke bina)
    float heightMesh(float x, float z) const;       // sirf zameen ki jaali ke liye (sadak ke neeche gaddha)
                

    Mesh base_;                  // sadkein + samundar (hamesha draw)
    std::vector<Chunk> chunks_;  // har block alag
    Collision col_;
    std::vector<Place> places_;    
    std::vector<StaffSpec> staff_;
    float hours_ = 17.6f;        // sunset se shuru
    bool inited_ = false;
    Vec3 lastAmbient_, lastSun_;
};