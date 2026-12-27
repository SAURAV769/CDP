#include <cstdio>
#include <cstring>
#include <string>
#include <android_native_app_glue.h>
#include <android/looper.h>
#include <chrono>
#include "Log.h"
#include "Renderer.h"
#include "ViewFrustum.h"
#include "Input.h"
#include "Shader.h"
#include "Mesh.h"
#include "Math.h"
#include "Camera.h"
#include "Collision.h"
#include "Player.h"
#include "World.h"
#include "Vehicle.h"
#include "NPC.h"
#include "Story.h"
#include "UI.h"
#include "StreetLight.h"
#include "TrafficSignal.h"


using Clock = std::chrono::steady_clock;
static float wrapPi(float a) {
    const float PI = 3.14159265f;
    while (a > PI) a -= 2.0f * PI;
    while (a < -PI) a += 2.0f * PI;
    return a;
}

struct CarOpt {
    const char* name;
    Vec3 color;
    int price;
    float maxSpeed;
    float accel;
};
static const CarOpt kCarOpts[3] = {
    {"RED SPORT",    Vec3(0.90f, 0.12f, 0.15f), 3000, 34.0f, 18.0f},
    {"YELLOW CAB",   Vec3(0.98f, 0.82f, 0.15f), 1500, 28.0f, 14.0f},
    {"TEAL COMPACT", Vec3(0.10f, 0.75f, 0.80f), 2000, 25.0f, 16.0f},
};
static const int kMyCar = 5;      // jo gaadi khareedne par badalti hai (khadi gaadiyon me se aakhri wali)
static const float kPlayerMaxHp = 250.0f;       // tumhari jaan. Zyada ya kam karna ho to yahi badlo


struct Game {
    android_app* app = nullptr;
    Renderer renderer;
    Input input;
    ShaderLib shaders;
    Camera camera;
    Player player;
    World world;
    NPCSystem npcs;
    Story story;
    UI ui;
    StreetLights lights;
    TrafficSignals signals;
    Camera dbgCam;                   // debug udta camera
    bool dbgOn = false;
    bool occOn = true;
    Vec3 dbgTarget;
    std::vector<DbgLine> dbgLines;
    Mat4 dbgVP;
    std::vector<HpBar> bars;          // sir ke upar ke HP bar
    Mat4 barVPm;
    ViewFrustum frameFr;             // is frame ka asli culling frustum (asli camera, camera ki aankh ka plane)

    void buildDebugLines() {
        dbgLines.clear();
        auto box = [&](Vec3 mn, Vec3 mx, Vec3 col) {
            Vec3 p[8];
            for (int i = 0; i < 8; i++)
                p[i] = Vec3((i & 1) ? mx.x : mn.x, (i & 2) ? mx.y : mn.y, (i & 4) ? mx.z : mn.z);
            static const int e[12][2] = {{0,1},{2,3},{4,5},{6,7},{0,2},{1,3},{4,6},{5,7},{0,4},{1,5},{2,6},{3,7}};
            for (const auto& ed : e) dbgLines.push_back({p[ed[0]], p[ed[1]], col});
        };

        // Har block ka dabba: rang culling ka natija batata hai
        for (const World::ChunkDbg& c : world.dbgChunks) {
            Vec3 col = c.state == 0 ? Vec3(0.2f, 1.0f, 0.3f)
                     : c.state == 1 ? Vec3(1.0f, 0.25f, 0.25f)
                     : c.state == 2 ? Vec3(1.0f, 0.65f, 0.1f) : Vec3(0.5f, 0.5f, 0.55f);
            box(c.mn, c.mx, col);
        }

        // Jo imaarat parda ban rahi hain (asli camera ke paas wali)
        Vec3 cp = camera.eye();
        for (const AABB& o : world.occluderBoxes()) {
            Vec3 c = (o.mn + o.mx) * 0.5f;
            if (length(c - cp) < 90.0f) box(o.mn, o.mx, Vec3(0.9f, 0.3f, 0.9f));
        }

        // Asli camera ka frustum (cyan)
        Vec3 f = normalize(camera.focus() - cp);
        Vec3 r = normalize(cross(f, Vec3(0.0f, 1.0f, 0.0f)));
        Vec3 u = cross(r, f);
        float farD = 80.0f, th = std::tan(camera.fovy * 0.5f), asp = renderer.aspect();
        Vec3 fc = cp + f * farD;
        Vec3 hr = r * (farD * th * asp), hu = u * (farD * th);
        Vec3 c0 = fc - hr - hu, c1 = fc + hr - hu, c2 = fc + hr + hu, c3 = fc - hr + hu;
        const Vec3 cy(0.2f, 0.9f, 1.0f);
        dbgLines.push_back({c0, c1, cy}); dbgLines.push_back({c1, c2, cy});
        dbgLines.push_back({c2, c3, cy}); dbgLines.push_back({c3, c0, cy});
        dbgLines.push_back({cp, c0, cy}); dbgLines.push_back({cp, c1, cy});
        dbgLines.push_back({cp, c2, cy}); dbgLines.push_back({cp, c3, cy});

        // 180 degree ki seema: camera ke peeche ki lakeer (iske peeche kuch draw nahi hota)
        Vec3 ff = normalize(Vec3(f.x, 0.0f, f.z));
        Vec3 rr = normalize(cross(ff, Vec3(0.0f, 1.0f, 0.0f)));
        dbgLines.push_back({cp - rr * 90.0f, cp + rr * 90.0f, Vec3(1.0f, 1.0f, 1.0f)});
    }
    int openPlace = -1;     // jis jagah ka panel khula hai
    int nearPlace = -1;     // jis jagah ke darwaze par player hai  
    float sleepT = -1.0f;            // >= 0 jab rest chal raha hai
    bool sleepApplied = false;
    std::string placeMsg;
    float placeMsgT = 0.0f;
    bool inside = false;             // ghar ke andar hai?
    float health = kPlayerMaxHp;
    int cash = 250000;
    int ownedType = -1;               // khareedi hui gaadi (0, 1, 2), -1 = abhi koi nahi
    int carSel = 0;                   // car store me abhi kaun si dikh rahi hai
    bool hasPistol = false;           // pistol khareedi hui hai ya nahi
    std::string shopMsg;
    float shopMsgT = 0.0f;
    int lastMissionIdx = 0;
    bool dead = false;
    float deadT = 0.0f;
    float hurtCd = 0.0f;         // ek hi gaadi se baar baar chot na lage
    float sinceHurt = 0.0f;
    float hurtFlash = 0.0f;
    float fadeIn = 0.0f;
    
    std::string savePath() const {
        return std::string(app->activity->internalDataPath) + "/save.txt";
    }
    
    void saveGame() {
        FILE* f = std::fopen(savePath().c_str(), "w");
        if (!f) return;
        std::fprintf(f, "%d %d %.3f %.2f %.2f %d %d %d\n", story.missionIndex(), story.stepIndex(),
                     world.hours(), player.pos().x, player.pos().z, cash, ownedType, hasPistol ? 1 : 0);
        std::fclose(f);
    }
    void autoSave() { if (ready) saveGame(); }

    void loadGame() {
        FILE* f = std::fopen(savePath().c_str(), "r");
        if (!f) return;
        int m = 0, s = 0, c = 2500, own = -1, pistol = 0;
        float h = 12.0f, x = 0.0f, z = 0.0f;
        int n = std::fscanf(f, "%d %d %f %f %f %d %d %d", &m, &s, &h, &x, &z, &c, &own, &pistol);
        std::fclose(f);
        if (n < 5) return;

        story.restore(m, s);
        world.setHours(h);
        if (n >= 7) {
            cash = c;
            ownedType = (own >= 0 && own < 3) ? own : -1;
            applyOwnedCar();
        }
        if (n >= 8) hasPistol = pistol != 0;
        player.teleport(Vec3(x, world.groundHeight(x, z), z));
        camera.snapTo(player.pos());
    }

    bool isHomePlace(int i) {
        return i >= 0 && i < (int)world.places().size() && !std::strcmp(world.places()[i].name, "HOME");
    }

    Vec3 carSpawn() const { return Vec3(83.5f, 0.0f, -64.5f); }       // car store ke saamne parking

    void applyOwnedCar() {
        if (ownedType < 0) return;
        const CarOpt& o = kCarOpts[ownedType];
        Vehicle& v = cars[kMyCar];
        v.recolor(o.color);
        v.maxSpeed = o.maxSpeed;
        v.accel = o.accel;
        v.setPose(carSpawn(), 0.0f, 0.0f, 0.0f, 0.0f);
    }

    void buyCar() {
        const CarOpt& o = kCarOpts[carSel];
        if (ownedType == carSel) {
            shopMsg = "YOU ALREADY OWN THIS CAR";
        } else if (cash < o.price) {
            shopMsg = "NOT ENOUGH CASH";
        } else {
            cash -= o.price;
            ownedType = carSel;
            applyOwnedCar();
            shopMsg = "PURCHASED! YOUR CAR IS PARKED OUTSIDE";
            saveGame();
        }
        shopMsgT = 3.0f;
    }

    void buyPistol() {
        const int kPistolPrice = 2000;
        if (hasPistol) {
            shopMsg = "YOU ALREADY HAVE A PISTOL";
        } else if (cash < kPistolPrice) {
            shopMsg = "NOT ENOUGH CASH";
        } else {
            cash -= kPistolPrice;
            hasPistol = true;
            shopMsg = "PISTOL PURCHASED - $2000";
            saveGame();
        }
        shopMsgT = 3.0f;
    }

    void onPlaceAction(const char* name, int slot) {
        if (!std::strcmp(name, "CAR STORE")) {
            if (slot == 0) carSel = (carSel + 1) % 3;
            else buyCar();
        } else if (!std::strcmp(name, "GUN STORE")) {
            if (slot == 0) buyPistol();
        } else if (!std::strcmp(name, "HEALTH & SUPPLY")) {
            if (slot == 0) { if (cash >= 200) { cash -= 200; health = std::min(kPlayerMaxHp, health + 50.0f); } }
            else if (slot == 1) { if (cash >= 500) { cash -= 500; health = kPlayerMaxHp; } }
        }
    }

    Vec3 hospitalSpawn() {
        for (const Place& p : world.places())
            if (!std::strcmp(p.name, "HOSPITAL")) return p.pos;
        return Vec3(-72.0f, 0.0f, 69.0f);
    }

    void hurt(float dmg) {
        if (dead || dmg <= 0.0f) return;
        health -= dmg;
        hurtFlash = 1.0f;
        sinceHurt = 0.0f;
        if (health <= 0.0f) {
            health = 0.0f;
            dead = true;
            deadT = 0.0f;
            openPlace = -1;
        }
    }

    void respawn() {
        Vec3 h = hospitalSpawn();
        drivingCar = -1;                                   // gaadi crash ki jagah par rahegi
        player.teleport(Vec3(h.x, world.groundHeight(h.x, h.z), h.z));
        camera.snapTo(player.pos());
        health = kPlayerMaxHp;
        dead = false;
        deadT = 0.0f;
        hurtCd = 1.0f;
        fadeIn = 1.0f;
        npcs.clearWanted();
        autoSave();
    }

    float fadeValue() const {
        if (dead) return deadT > 2.7f ? std::min(1.0f, (deadT - 2.7f) / 0.8f) : 0.0f;   // maut ke baad kaali hoti screen
        return fadeIn > 0.0f ? std::min(1.0f, fadeIn) : 0.0f;                           // respawn ke baad wapas khulti
    }
          
    int fpsFrames = 0;
    float fps = 0.0f;
    Clock::time_point fpsLast = Clock::now();
    bool nearCar = false;
    Vec3 hudPos;

    static const int kCars = 6;
    Vehicle cars[kCars];
    int drivingCar = -1;          // -1 = paidal

    bool hasFocus = false;
    bool ready = false;
    Clock::time_point lastFrame = Clock::now();

    bool isActive() const { return hasFocus && renderer.isReady(); }

    void ensureInit() {
        if (ready) return;
        world.init();
        auto gfn = [this](float x, float z) { return world.groundHeight(x, z); };
        player.groundFn = gfn;
        camera.groundFn = gfn;
        camera.collision = &world.collision();
        camera.cullFovScale = 1.25f;
        dbgCam.focusHeight = 0.0f;
        dbgCam.distance = 70.0f;
        dbgCam.nearZ = 0.5f;
        dbgCam.farZ = 700.0f;
        dbgCam.minEyeHeight = 0.5f;
        dbgCam.followSpeed = 14.0f;
        npcs.occluded = [this](Vec3 a, Vec3 b) { return world.isOccluded(a, b); };
        lights.occluded = [this](Vec3 a, Vec3 b) { return world.isOccluded(a, b); };
        signals.occluded = [this](Vec3 a, Vec3 b) { return world.isOccluded(a, b); };
        for (int i = 0; i < kCars; i++) cars[i].groundFn = gfn;        
        player.init(Vec3(0, 0, 0));                 // chaurahe ke beech
        player.worldHalfSize = world.halfSize() - 1.0f;

        const float PI = 3.14159265f;

        cars[0].init(Vec3(-5.3f, 0, 10),    0.0f,        Vec3(0.90f, 0.15f, 0.25f));
        cars[1].init(Vec3( 5.3f, 0, -14),   PI,          Vec3(0.10f, 0.75f, 0.80f));
        cars[2].init(Vec3(-53.3f, 0, 30),   0.0f,        Vec3(0.98f, 0.82f, 0.15f));
        cars[3].init(Vec3( 53.3f, 0, -40),  PI,          Vec3(0.95f, 0.45f, 0.70f));
        cars[4].init(Vec3( 22.0f, 0, 5.3f),  PI * 0.5f,  Vec3(0.92f, 0.92f, 0.95f));
        // Police car at police station - drivable with round wheels
        cars[5].init(Vec3(16.0f, 0, -14.5f), 0.0f, Vec3(0.08f, 0.08f, 0.09f));

        npcs.init();
        npcs.addStaff(world.staff());
        // Police officers: spawn near some locations.
        // We'll spawn 2 police at the hospital area and 2 near the main road, patrolling.
        std::vector<Vec3> policePos = {
            Vec3(-72.0f, 0.0f, 69.0f),        // near hospital
            Vec3( 68.0f, 0.0f, -68.0f),       // near main road intersection
            Vec3( 20.0f, 0.0f,  15.0f),       // near downtown
            Vec3(-25.0f, 0.0f, -20.0f)        // near another area
        };
        npcs.addPolice(policePos);
        lights.init();
        signals.init();
        npcs.setSignals(&signals);        
        npcs.setCollision(&world.collision());
        npcs.groundFn = gfn;
        story.init();
         
        story.timedChallenges = true;
        
       //world.setHours(17.9f);      // TEST: sooraj doobta hua
     //   world.paused = true;        // TEST: samay yahin ruka rahe
        
        camera.snapTo(player.pos());
        loadGame();
        lastMissionIdx = story.missionIndex();      // restore ki hui missions ka inaam dobara na mile
        ready = true;
    }

    void update(float dt) {
        input.setDriveMode(drivingCar >= 0 && !dead);        // gaadi me: joystick ki jagah buttons
        input.update(dt);
        ensureInit();

        if (input.occPressed()) {
            occOn = !occOn;
            world.occlusionEnabled = occOn;
        }
        if (input.debugPressed()) {
            dbgOn = !dbgOn;
            world.recordDebug = dbgOn;
            if (dbgOn) {
                dbgTarget = camera.focus();
                dbgCam.snapTo(dbgTarget);
                dbgCam.setYaw(camera.yaw());
                dbgCam.setPitch(0.95f);
                dbgCam.distance = 70.0f;
            }
        }

        // ---- Story ----
        Vec3 carPos[kCars];
        for (int i = 0; i < kCars; i++) carPos[i] = cars[i].pos();
        Story::Context sc;
        sc.focusPos = (drivingCar >= 0) ? cars[drivingCar].pos() : player.pos();
        sc.drivingCar = drivingCar;
        sc.actionPressed = input.pressed(BTN_ACTION);
        sc.carPos = carPos;
        sc.carCount = kCars;
        story.update(dt, sc);

        if (shopMsgT > 0.0f) shopMsgT -= dt;

        // Mission poora hone par inaam
        int mi = story.missionIndex();
        if (mi > lastMissionIdx) {
            cash += (mi - lastMissionIdx) * 1000;
            lastMissionIdx = mi;
            saveGame();
        }

        bool storyCut = story.inCutscene();
        bool closedThisFrame = false;
        if (openPlace >= 0 && input.pressed(BTN_ACTION)) {       // Action se panel band
            openPlace = -1;
            closedThisFrame = true;
        }

        // Panel ke vikalp: JUMP (A) aur RUN (B) button
        if (openPlace >= 0) {
            const char* pn = world.places()[openPlace].name;
            if (!std::strcmp(pn, "POLICE STATION") && npcs.wantedLevel() > 0) {
                // Arrest: wanted clear, fine deducted
                int wl = npcs.wantedLevel();
                npcs.clearWanted();
                cash = std::max(0, cash - 500 * std::max(1, wl));
                hudFlash = 1.0f;
                openPlace = -1;
            } else {
                if (input.pressed(BTN_JUMP)) onPlaceAction(pn, 0);
                if (input.pressed(BTN_SPRINT)) onPlaceAction(pn, 1);
            }
        }

        bool cut = storyCut || openPlace >= 0 || closedThisFrame || dead || dbgOn;
        

        Vec3 rp;
        if (story.takeRespawn(rp)) {        // mission fail: shuruaati jagah par wapas
            if (drivingCar >= 0)
                cars[drivingCar].setPose(rp, cars[drivingCar].yaw(), 0.0f, 0.0f, 0.0f);
            else
                player.teleport(rp);
            camera.snapTo(rp);
        }

        // Action: paas ki gaadi me baitho / gaadi se utro
                // Paas ki jagah (paidal ho to)
        nearPlace = -1;
        if (drivingCar < 0 && !cut) {
            const std::vector<Place>& pls = world.places();
            float bd = 1e9f;
            for (int i = 0; i < (int)pls.size(); i++) {
                if (isHomePlace(i)) continue;
                float dx = player.pos().x - pls[i].pos.x, dz = player.pos().z - pls[i].pos.z;
                float d = std::sqrt(dx * dx + dz * dz);
                if (d < pls[i].radius && d < bd) { bd = d; nearPlace = i; }
            }
        }

        // Action: gaadi me baitho/utro, ya jagah ka panel kholo
        if (!cut && input.pressed(BTN_ACTION)) {
            if (drivingCar >= 0) {
                player.teleport(cars[drivingCar].exitPoint());
                drivingCar = -1;
            } else {
                int best = -1;
                float bestD = 4.5f;
                for (int i = 0; i < kCars; i++) {
                    float d = length(cars[i].pos() - player.pos());
                    if (d < bestD) { bestD = d; best = i; }
                }
                if (best >= 0) drivingCar = best;
                else if (nearPlace >= 0) openPlace = nearPlace;
            }
        }
        
        bool driving = drivingCar >= 0;

        if (!dbgOn) {
            camera.update(dt, input);
        } else {
            // Debug camera: joystick se khiskao, swipe se ghumao, JUMP/RUN se zoom
            Vec3 pan = dbgCam.forwardFlat() * input.moveY() + dbgCam.rightFlat() * input.moveX();
            dbgTarget = dbgTarget + pan * (60.0f * dt);
            if (input.down(BTN_JUMP)) dbgCam.distance = std::min(400.0f, dbgCam.distance + 60.0f * dt);
            if (input.down(BTN_SPRINT)) dbgCam.distance = std::max(8.0f, dbgCam.distance - 60.0f * dt);
            dbgCam.setTarget(dbgTarget);
            dbgCam.update(dt, input);
        }

        if (!cut) {
            if (driving) {
                Vehicle& c = cars[drivingCar];
                if (std::fabs(input.lookX()) < 0.0005f && std::fabs(c.speed()) > 2.0f) {
                    float target = c.yaw() + 3.14159265f;
                    camera.setYaw(camera.yaw() + wrapPi(target - camera.yaw()) * (1.0f - std::exp(-2.0f * dt)));
                }
            } else {
                player.update(dt, input, camera, world.collision());
            }
        }

        for (int i = 0; i < kCars; i++) {
            cars[i].update(dt, input, (i == drivingCar) && !cut, world.collision(), world.halfSize());
        }

        // Police car (index 5) chases player when wanted level > 0
        if (npcs.wantedLevel() > 0 && drivingCar != 5 && !cut) {
            Vec3 target = driving ? cars[drivingCar].pos() : player.pos();
            Vec3 p = cars[5].pos();
            Vec3 d = target - p; d.y = 0.0f;
            float dist = length(d);
            float desiredYaw = (dist > 0.5f) ? std::atan2(d.x, d.z) : cars[5].yaw();
            float newYaw = cars[5].yaw() + wrapPi(desiredYaw - cars[5].yaw()) * (1.0f - std::exp(-4.0f * dt));
            float spd = (dist > 8.0f) ? (14.0f + 2.0f * npcs.wantedLevel()) : 6.0f;
            Vec3 fwd = Vec3(std::sin(newYaw), 0.0f, std::cos(newYaw));
            Vec3 newPos = p + fwd * (spd * dt);
            newPos.y = gfn ? gfn(newPos.x, newPos.z) : 0.0f;
            cars[5].setPose(newPos, newYaw, spd, 0.0f, dt);
        }

        Vec3 focus = driving ? cars[drivingCar].pos() : player.pos();
        if (driving) player.teleport(focus);
        camera.setTarget(focus);
        camera.distance += ((driving ? 9.0f : 6.5f) - camera.distance) * (1.0f - std::exp(-4.0f * dt));

        // Cutscene camera
        Vec3 ce, cf;
        if (story.cutsceneCamera(ce, cf)) camera.setOverride(ce, cf);
        else camera.clearOverride();
        
        
        hudPos = focus;
        nearCar = false;
        if (!driving && !cut) {
            for (int i = 0; i < kCars; i++)
                if (length(cars[i].pos() - player.pos()) < 4.5f) nearCar = true;
        }
        world.update(dt);
        npcs.update(dt);
        lights.update(dt, camera.eye());
        signals.update(dt);                
        npcs.setCollision(&world.collision());
        
        // ---- Takkar ----
        Vec3 ob[kCars];
        for (int i = 0; i < kCars; i++) ob[i] = cars[i].pos();
        npcs.setObstacles(ob, kCars);

        for (int i = 0; i < kCars; i++) {
            for (int j = i + 1; j < kCars; j++) cars[i].collideWith(cars[j]);
            npcs.collideWith(cars[i]);
                        lights.collideWith(cars[i]);
        }
        

         npcs.setPlayerPos(driving ? Vec3(100000.0f, 0.0f, 100000.0f) : player.pos());
         npcs.setFocusPos(focus);

        // Paidal player gaadiyon aur logon ke andar se nahi nikal sakta
        if (!driving && !cut) {
            Vec3 pp = player.pos();
            bool moved = false;
            for (int i = 0; i < kCars; i++) moved |= cars[i].pushOut(pp, player.radius);
            moved |= npcs.pushOut(pp, player.radius);
            moved |= npcs.pushOutPeds(pp, player.radius);
                        moved |= lights.pushOut(pp, player.radius);
            if (moved) player.nudge(pp);
        }
        npcs.hitByVehicles(cars, kCars);
        npcs.enforceBounds();

        // ---- Nuksan (health) ----
        if (hurtCd > 0.0f) hurtCd -= dt;
        if (hurtFlash > 0.0f) hurtFlash -= 1.6f * dt;
        if (fadeIn > 0.0f) fadeIn -= dt;

        float impacts[kCars];
        for (int i = 0; i < kCars; i++) impacts[i] = cars[i].takeImpact();      // har frame saaf
        for (int i = 0; i < kCars; i++)                           // gaadiyon ko takkar ki chot
            if (impacts[i] * 3.6f >= Vehicle::kDamageMinKmh)
                cars[i].damage((impacts[i] - 4.0f) * Vehicle::kDamageScale);

        if (!dead) {
            sinceHurt += dt;

            // 1) Paidal player ko gaadi ne maara
            if (!driving && hurtCd <= 0.0f) {
                float sp = npcs.vehicleHitSpeed(player.pos(), player.radius);
                for (int i = 0; i < kCars; i++)
                    sp = std::max(sp, cars[i].impactOn(player.pos(), player.radius));
                if (sp > 3.0f) {
                    hurt((sp - 2.0f) * 6.0f);
                    hurtCd = 0.7f;
                }
            }

            // 2) Gaadi chalate waqt takkar
            if (driving && impacts[drivingCar] > 8.0f) hurt((impacts[drivingCar] - 8.0f) * 2.5f);

            // 2b) Police ka hamla
            float pdmg = npcs.takePoliceDamage();
            if (pdmg > 0.0f) hurt(pdmg);

            // 3) 6 second kuch na lage to dheere dheere theek
            if (!dead && health < kPlayerMaxHp && sinceHurt > 6.0f)
                health = std::min(kPlayerMaxHp, health + 5.0f * dt);
        } else {
            deadT += dt;
            if (deadT >= 3.5f) respawn();
        }
    }

    void render() {
        renderer.beginFrame();
        int gen = renderer.contextGeneration();
        if (shaders.ensure(gen)) {
            ensureInit();

            // Debug me udta camera se dikhate hain, par culling hamesha asli camera se hoti hai
            const Camera& rc = dbgOn ? dbgCam : camera;
            Mat4 vp = rc.viewProj(renderer.aspect());

            // Asli camera ka frustum + camera ki aankh se guzarne wala plane: sab draw code yahi use karta hai
            Vec3 cEye = camera.eye();
            Vec3 cFocus = camera.focus();
            frameFr.setReal(camera.cullViewProj(renderer.aspect()), cEye, 6.0f);
            ViewFrustum::frame_ = &frameFr;

            lights.apply(shaders, hudPos, world.nightFactor());
            world.lightCount = (float)lights.activeCount();
            const bool indoorCam = world.indoorAt(camera.eye());       // dukaan/ghar ke andar?
            world.draw(shaders, rc, renderer.aspect(), gen, dbgOn ? &camera : nullptr);

            if (!indoorCam) {
                ViewFrustum fr;
                fr.set(vp);
                for (int i = 0; i < kCars; i++) {
                    Vec3 cpos = cars[i].pos();
                    bool vis = (i == drivingCar) ||
                               (fr.visible(cpos + Vec3(0.0f, 1.0f, 0.0f), 3.5f, cEye, 110.0f) &&
                                !world.isOccluded(cpos + Vec3(-2.3f, 0.0f, -2.3f), cpos + Vec3(2.3f, 2.0f, 2.3f)));
                    if (vis) cars[i].draw(shaders, vp, gen);
                }
            }
            Vec3 camFwd = normalize(cFocus - cEye);
            if (!indoorCam) npcs.draw(shaders, vp, cEye, camFwd, gen);
            npcs.drawStaff(shaders, vp, cEye, gen, world.lastAmbient(), world.lastSunColor());
            if (!indoorCam) npcs.drawPolice(shaders, vp, cEye, gen);
            if (drivingCar < 0) player.draw(shaders, vp, gen);
            if (!indoorCam) {
                lights.draw(shaders, vp, cEye, camFwd, gen, world.nightFactor(),
                            world.lastAmbient(), world.lastSunColor());
                signals.draw(shaders, vp, cEye, gen, world.lastAmbient(), world.lastSunColor(),
                             (float)lights.activeCount());
            }
            story.drawMarker(shaders, vp, gen);

            fpsFrames++;
            {
                Clock::time_point t = Clock::now();
                float el = std::chrono::duration<float>(t - fpsLast).count();
                if (el >= 0.5f) {
                    fps = fpsFrames / el;
                    fpsFrames = 0;
                    fpsLast = t;
                }
            }

            if (dbgOn) {
                buildDebugLines();
                dbgVP = vp;
            }

            bars.clear();
            npcs.collectBars(cEye, bars);
            for (int i = 0; i < kCars; i++) {
                if (cars[i].hurtAge() <= 0.0f || i == drivingCar) continue;
                if (length(cars[i].pos() - cEye) > 45.0f) continue;
                bars.push_back({cars[i].pos() + Vec3(0.0f, 2.6f, 0.0f), cars[i].hpFrac(),
                                std::min(1.0f, cars[i].hurtAge()), 2.4f});
            }
            barVPm = vp;

            Hud hud;
            hud.driving = (drivingCar >= 0);
            hud.nearCar = nearCar;
            hud.speedKmh = hud.driving ? std::fabs(cars[drivingCar].speed()) * 3.6f : 0.0f;
            hud.hours = world.hours();
            hud.pos = hudPos;
            hud.camYaw = camera.yaw();
            hud.fps = fps;
            hud.places = &world.places();
            hud.placeNear = nearPlace;
            hud.placeOpen = openPlace;
            hud.health = health;
            hud.maxHealth = kPlayerMaxHp;
            hud.carHp = (drivingCar >= 0) ? cars[drivingCar].hpFrac() : -1.0f;
            hud.bars = &bars;
            hud.barVP = &barVPm;
            hud.fovY = rc.fovy;
            hud.dead = dead;
            hud.deadT = deadT;
            hud.hurt = std::max(0.0f, hurtFlash);
            hud.fade = fadeValue();
            hud.cash = cash;
            hud.wanted = npcs.wantedLevel();
            hud.shopSel = carSel;
            hud.shopName = kCarOpts[carSel].name;
            hud.shopPrice = kCarOpts[carSel].price;
            hud.shopSpeed = (kCarOpts[carSel].maxSpeed - 20.0f) / 16.0f;
            hud.shopAccel = (kCarOpts[carSel].accel - 10.0f) / 10.0f;
            hud.shopOwned = (ownedType == carSel);
            hud.shopMsg = shopMsgT > 0.0f ? shopMsg.c_str() : "";
            hud.dbgOn = dbgOn;
            hud.occOn = occOn;
            hud.dbgDrawn = world.statDrawn;
            hud.dbgFrustum = world.statFrustum;
            hud.dbgOccl = world.statOcc;
            hud.dbgFar = world.statFar;
            hud.dbgObjTested = world.statObjTested;
            hud.dbgObjOcc = world.statObjOcc;
            hud.dbgLines = &dbgLines;
            hud.dbgVP = &dbgVP;
            ui.draw(renderer, input, story, hud);
        }
        renderer.endFrame();
    }
};
    
    
static void onAppCmd(android_app* app, int32_t cmd) {
    Game* g = static_cast<Game*>(app->userData);
    switch (cmd) {
        case APP_CMD_INIT_WINDOW:
            if (app->window) {
                g->renderer.init(app->window);
                g->lastFrame = Clock::now();
            }
            break;
        case APP_CMD_TERM_WINDOW:
            g->autoSave();
            g->renderer.shutdown();
            break;
        case APP_CMD_PAUSE:
            g->autoSave();
            break;   
        case APP_CMD_WINDOW_RESIZED:
        case APP_CMD_CONFIG_CHANGED:
            g->renderer.resize();
            break;
        case APP_CMD_GAINED_FOCUS:
            g->hasFocus = true;
            g->lastFrame = Clock::now();
            break;
        case APP_CMD_LOST_FOCUS:
            g->hasFocus = false;
            break;
        default:
            break;
    }
}

static int32_t onInputEvent(android_app* app, AInputEvent* event) {
    Game* g = static_cast<Game*>(app->userData);
    return g->input.handleEvent(event, g->renderer.width(), g->renderer.height()) ? 1 : 0;
}

void android_main(android_app* app) {
    LOGI("CDP starting");

    Game game;
    game.app = app;
    app->userData = &game;
    app->onAppCmd = onAppCmd;
    app->onInputEvent = onInputEvent;

    while (true) {
        int events = 0;
        android_poll_source* source = nullptr;

        // Active: don't block. Paused/background: sleep until an event arrives.
        while (ALooper_pollOnce(game.isActive() ? 0 : -1, nullptr, &events,
                               reinterpret_cast<void**>(&source)) >= 0) {
            if (source) source->process(app, source);

            if (app->destroyRequested) {
                game.renderer.shutdown();
                LOGI("CDP exiting");
                return;
            }
        }

        if (game.isActive()) {
            auto now = Clock::now();
            float dt = std::chrono::duration<float>(now - game.lastFrame).count();
            game.lastFrame = now;
            if (dt > 0.05f) dt = 0.05f;   // clamp: lag spike ke baad physics na toote

            game.update(dt);
            game.render();
        }
    }
}