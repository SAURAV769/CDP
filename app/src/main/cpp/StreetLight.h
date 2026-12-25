#pragma once
#include <vector>
#include <functional>
#include "Math.h"
#include "Mesh.h"
#include "Shader.h"
#include "Vehicle.h"

class StreetLights {
public:
    void init();                                 // CPU: meshes + jagah (GL ki zarurat nahi)
    void update(float dt, Vec3 camPos);          // girne ka animation + dobara khada karna
    void collideWith(const Vehicle& v);          // gaadi ne chhua to khamba gir jata hai
    bool pushOut(Vec3& p, float radius) const;   // paidal player khade khambe ke andar na jaye
    int activeCount() const { return activeCount_; }

    // ---- Tuning ----
    float intensity = 1.2f;    // roshni ki taqat (pehle 2.4 thi). Kam = halki
    float range = 28.0f;       // kitni door tak roshni jaye (meter). Pehle 34 thi
    std::function<bool(Vec3, Vec3)> occluded;     // dabba imaarat ke peeche chhupa hai? (World ne bhara)
    
        
    // world.draw se PEHLE call karo: paas ke 6 jalte khambon ko shader me bhejta hai
    void apply(ShaderLib& shaders, Vec3 focus, float night);

    // world.draw ke baad call karo (khambe + lamp ki chamakti plate)
    void draw(ShaderLib& shaders, const Mat4& viewProj, Vec3 camPos, Vec3 camFwd,
              int contextGeneration, float night, Vec3 restoreAmbient, Vec3 restoreSun);

private:
    struct Light {
        Vec3 pos;
        float armYaw = 0.0f;       // arm kis taraf (sadak ki taraf)
        int state = 0;             // 0 khada, 1 gir raha, 2 gira hua
        float angle = 0.0f, angVel = 0.0f, fallYaw = 0.0f;
        float fallenTime = 0.0f;
    };

    static Vec3 headPos(const Light& L);         // lamp ki jagah (roshni yahin se aati hai)

    std::vector<Light> lights_;
    Mesh pole_, glow_;
    int activeCount_ = 0;
};