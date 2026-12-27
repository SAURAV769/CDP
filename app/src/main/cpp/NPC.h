#pragma once
#include <vector>
#include "Math.h"
#include "Mesh.h"
#include "Shader.h"
#include "Vehicle.h"
#include "Collision.h"
#include "Places.h"
#include "HpBar.h"
#include <functional>

class TrafficSignals;

// Police light bar states
enum class PoliceLightState {
    OFF,
    BLUE_FLASH,
    RED_FLASH,
    BLUE_RED_FLASH
};

struct PolicePed {
    Vec3 pos;           // position
    Vec3 home;          // spawn/patrol point
    Vec3 fwd;           // forward direction
    Vec3 kvel;          // knockback velocity
    float yaw = 0.0f;   // rotation
    float speed = 0.0f; // movement speed
    float phase = 0.0f; // animation phase
    float hp = 100.0f;  // health
    float maxHp = 100.0f;
    float hurtT = 0.0f; // hurt timer
    float knockT = 0.0f; // knock timer
    float knockAge = 0.0f;
    float fall = 0.0f;
    float attackCd = 0.0f;
    PoliceLightState lightState = PoliceLightState::OFF;
    float lightTimer = 0.0f;
    bool isArmed = false; // has weapon drawn
    bool dispatched = false; // spawned because of wanted level
};

class NPCSystem {
public:
    // Sirf CPU par meshes + spawn (GL ki zarurat nahi)
    void init(int pedCount = 36, int carCount = 12);
    void update(float dt);
    void setCollision(const Collision* c) { world_ = c; }
    std::function<float(float, float)> groundFn;   // (x, z) -> zameen ki unchai
    void setPlayerPos(Vec3 p) { playerPos_ = p; }
    void setFocusPos(Vec3 p) { focusPos_ = p; }
    // Wanted / Police system
    void addWanted(int amount = 1);
    void clearWanted();
    int wantedLevel() const { return wantedLevel_; }
    float takePoliceDamage();
    // Dukaan ke karmchari (store malik, helper, customer, salesman)
    void addStaff(const std::vector<StaffSpec>& s);
    // Police officers
    void addPolice(const std::vector<Vec3>& positions);
    // world.draw ke baad: bahar wale bahar ki roshni me, andar wale andar ki roshni me
    void drawStaff(ShaderLib& shaders, const Mat4& viewProj, Vec3 camPos, int contextGeneration,
                   Vec3 restoreAmbient, Vec3 restoreSun);
    void drawPolice(ShaderLib& shaders, const Mat4& viewProj, Vec3 camPos, int contextGeneration);
    void setSignals(const TrafficSignals* s) { signals_ = s; }
        
        // Har frame sabse aakhir me (saari takkar ke baad) chalao: koi insaan imaarat ke andar na rahe
    void enforceBounds();
    bool pushOutPeds(Vec3& p, float radius);     // player aur paidal log ek doosre ko dhakelte hain
        // Gaadiyon se takkar (player ki / khadi gaadiyan). Traffic ki takkar andar hi check hoti hai.
    void hitByVehicles(const Vehicle* v, int n);
    // Gaadiyan jo traffic ke raste me aa sakti hain (khadi gaadiyan + player ki gaadi)
    void setObstacles(const Vec3* p, int n) { obst_.assign(p, p + n); }
    // Traffic ki gaadiyon se takkar
    void collideWith(Vehicle& other);
    bool pushOut(Vec3& p, float radius) const;
    float vehicleHitSpeed(Vec3 p, float radius) const;     // traffic ki kaun si gaadi p par takra rahi hai (speed)
    
    // shaders.world pehle se use() + lights set hone chahiye (World::draw ke baad)
    void draw(ShaderLib& shaders, const Mat4& viewProj, Vec3 camPos, Vec3 camForward,
              int contextGeneration);
    // Chot khaye hue log/karmchari/gaadiyon ke sir ke upar ke HP bar
    void collectBars(Vec3 camPos, std::vector<HpBar>& out) const;

    float cullDistance = 85.0f;   // isse door wale draw nahi hote
    std::function<bool(Vec3, Vec3)> occluded;     // dabba imaarat ke peeche chhupa hai? (World ne bhara)

private:
    struct Ped {
        int bi = 0, bj = 0;        // kis block ke footpath par
        float s = 0;               // perimeter par kitna chal chuka
        float speed = 1.5f;
        int sign = 1;              // +1 ya -1 (ghadi ki disha / ulti)
        int variant = 0;
        float phase = 0, yaw = 0;
        float hp = 100.0f, maxHp = 100.0f;
        float hurtT = 0.0f;            // > 0 = abhi chot lagi thi
        Vec3 pos;
        Vec3 off;              // footpath se hat gaya (dhakke ke baad)
        Vec3 kvel;             // dhakke ki speed
        float knockT = 0.0f;   // > 0 = gira hua
        float knockAge = 0.0f;
        float fall = 0.0f;
        float wait = 0.0f;     // gaadi ke saamne kitni der se ruka hai
        bool patrol = false;   // random target mode
        Vec3 patrolTo;         // random destination target
        float pause = 0.0f;    // wait at destination
    };

    struct Car {
        Vehicle v;
        Vec3 pos;
        float yaw = 0, speed = 0, cruise = 10.0f, steer = 0;
        int dir = 0;               // 0:+Z 1:+X 2:-Z 3:-X
        int tx = 0, tz = 0;        // jis chaurahe ki taraf ja rahi hai (line index)
        int plan = 0;              // 0 seedha, 1 left, 2 right
        bool turning = false;
        float turned = 0;
        float stuck = 0.0f;        // kitni der se deewar/tree me atki hai
        float recover = 0.0f;      // > 0 = peeche hat rahi hai
        float offLane = 0.0f;      // kitni der se lane se bahut door hai
        int tries = 0;             // peeche hatne ki koshishein        
    };

    void spawnCar(Car& c);
    void pickPlan(Car& c);
    void stepCar(Car& c, float dt);
    bool mustYield(const Car& c) const;
    void finishTurn(Car& c);
    void snapToLane(Car& c);    
    void pedPose(const Ped& p, Vec3& pos, Vec3& fwd) const;
    void checkHits(Vec3 vpos, Vec3 vfwd, float vspeed, bool isPlayerCar = false);
    void spawnPoliceNear(Vec3 target, int count);
    void keepOut(Ped& p);      // imaarat/ped ko deewar se bahar rakho
    void keepOutPolice(PolicePed& cop);
    void bounce(Ped& p, float dx, float dz);   // tree/imaarat se takra kar sadak ki taraf uchhalna
        
    float rnd01();
    int rndInt(int n);

    std::vector<Ped> peds_;
    std::vector<Car> cars_;
    std::vector<PolicePed> policePeds_;
    std::vector<Vec3> extra_;  // khadi/player ki gaadiyon ke gol (rukavat)
    std::vector<Vec3> obst_;
    struct Staff {
        StaffSpec s;
        Vec3 pos;
        float yaw = 0.0f;
        float phase = 0.0f;
        float pause = 0.0f;
        bool toB = true;
        float hp = 100.0f, maxHp = 100.0f, hurtT = 0.0f;
        float knockT = 0.0f, knockTotal = 0.0f, fall = 0.0f;
    };
    std::vector<Staff> staff_;
    const Collision* world_ = nullptr;
    const TrafficSignals* signals_ = nullptr;        
    Vec3 playerPos_ = Vec3(100000.0f, 0.0f, 100000.0f);
    Vec3 focusPos_ = Vec3(0.0f, 0.0f, 0.0f);
    int wantedLevel_ = 0;
    float wantedTimer_ = 0.0f;
    float dispatchTimer_ = 0.0f;
    float policeDamage_ = 0.0f;
    Mesh bodies_[6];
    Mesh legs_[2];
    Mesh policeBody_;
    Mesh policeLegs_;
    Mesh policeLightRed_;
    Mesh policeLightBlue_;
    unsigned rng_ = 20261212u;
};