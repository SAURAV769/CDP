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
#include "PlaceMarker.h"


using Clock = std::chrono::steady_clock;
static float wrapPi(float a) {
    const float PI = 3.14159265f;
    while (a > PI) a -= 2.0f * PI;
    while (a < -PI) a += 2.0f * PI;
    return a;
}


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
    PlaceMarkers markers;
    int openPlace = -1;     // jis jagah ka panel khula hai
    int nearPlace = -1;     // jis jagah ke darwaze par player hai  
    float sleepT = -1.0f;            // >= 0 jab rest chal raha hai
    bool sleepApplied = false;
    std::string placeMsg;
    float placeMsgT = 0.0f;
    bool inside = false;             // ghar ke andar hai?
    float camIn = 0.0f;              // 0 = camera bahar jaisa, 1 = ghar ke kamre ke andar bandha
    
    std::string savePath() const {
        return std::string(app->activity->internalDataPath) + "/save.txt";
    }

    void saveGame() {
        FILE* f = std::fopen(savePath().c_str(), "w");
        if (!f) return;
        std::fprintf(f, "%d %d %.3f %.2f %.2f %d\n", story.missionIndex(), story.stepIndex(),
                     world.hours(), player.pos().x, player.pos().z, inside ? 1 : 0);
        std::fclose(f);
    }

    void autoSave() { if (ready) saveGame(); }

    void loadGame() {
        FILE* f = std::fopen(savePath().c_str(), "r");
        if (!f) return;
        int m = 0, s = 0, ins = 0;
        float h = 12.0f, x = 0.0f, z = 0.0f;
        int n = std::fscanf(f, "%d %d %f %f %f %d", &m, &s, &h, &x, &z, &ins);
        std::fclose(f);
        if (n < 5) return;

        story.restore(m, s);
        world.setHours(h);
        if (n >= 6 && ins) {
            inside = true;                         // ghar ke andar band hua tha: andar hi khulega
            x = std::max(-HomeInterior::kHalfX + 0.6f, std::min(HomeInterior::kHalfX - 0.6f, x));
            z = std::max(-HomeInterior::kHalfZ + 0.6f, std::min(HomeInterior::kHalfZ - 0.6f, z));
            player.teleport(Vec3(x, HomeInterior::kFloorY, z));
        } else {
            player.teleport(Vec3(x, world.groundHeight(x, z), z));
        }
        camera.snapTo(player.pos());
    }

    bool isHomePlace(int i) {
        return i >= 0 && i < (int)world.places().size() && !std::strcmp(world.places()[i].name, "HOME");
    }

    Vec3 homeDoorPos() {
        for (const Place& p : world.places())
            if (!std::strcmp(p.name, "HOME")) return p.pos;
        return Vec3(231.5f, 0.0f, 93.0f);
    }

    void enterHome() {
        inside = true;
        openPlace = -1;
        player.teleport(interior.spawnPos());
        camera.snapTo(player.pos());
        saveGame();
    }

    void exitHome() {
        inside = false;
        Vec3 p = homeDoorPos();
        player.teleport(Vec3(p.x, world.groundHeight(p.x, p.z), p.z));
        camera.snapTo(player.pos());
        saveGame();
    }

    void onPlaceAction(const char* name, int slot) {
        if (!std::strcmp(name, "HOME")) {
            if (slot == 0) {
                saveGame();
            } else {
                openPlace = -1;                 // panel band, neend shuru
                sleepT = 0.0f;
                sleepApplied = false;
            }
        }
    }

    float fadeValue() const {
        if (sleepT < 0.0f) return 0.0f;
        return sleepT < 0.7f ? sleepT / 0.7f : std::max(0.0f, (1.6f - sleepT) / 0.9f);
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
        interior.init();    
        markers.init(world.places());
        auto gfn = [this](float x, float z) { return world.groundHeight(x, z); };
        auto pfn = [this](float x, float z) {
            return inside ? HomeInterior::kFloorY : world.groundHeight(x, z);
        };
        player.groundFn = pfn;
        camera.groundFn = pfn;
        for (int i = 0; i < kCars; i++) cars[i].groundFn = gfn;        
        player.init(Vec3(0, 0, 0));                 // chaurahe ke beech
        player.worldHalfSize = world.halfSize() - 1.0f;

        const float PI = 3.14159265f;
                
        cars[0].init(Vec3(-5.3f, 0, 10),    0.0f,        Vec3(0.90f, 0.15f, 0.25f));
        cars[1].init(Vec3( 5.3f, 0, -14),   PI,          Vec3(0.10f, 0.75f, 0.80f));
        cars[2].init(Vec3(-53.3f, 0, 30),   0.0f,        Vec3(0.98f, 0.82f, 0.15f));
        cars[3].init(Vec3( 53.3f, 0, -40),  PI,          Vec3(0.95f, 0.45f, 0.70f));
        cars[4].init(Vec3( 22.0f, 0, 5.3f),  PI * 0.5f,  Vec3(0.92f, 0.92f, 0.95f));
        cars[5].init(Vec3(-30.0f, 0, -5.3f), -PI * 0.5f, Vec3(0.55f, 0.35f, 0.90f));
        
        npcs.init();
        lights.init();
        signals.init();
        npcs.setSignals(&signals);        
        npcs.setCollision(&world.collision());
        story.init();
         
        story.timedChallenges = true;
        
       //world.setHours(17.9f);      // TEST: sooraj doobta hua
     //   world.paused = true;        // TEST: samay yahin ruka rahe
        
        camera.snapTo(player.pos());
        loadGame();    
        ready = true;
    }

    void update(float dt) {
        input.update(dt);
        ensureInit();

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

                // Rest (neend) ka timer + panel ka sandesh
        if (placeMsgT > 0.0f) placeMsgT -= dt;
        if (sleepT >= 0.0f) {
            sleepT += dt;
            if (!sleepApplied && sleepT >= 0.7f) { world.setHours(6.0f); sleepApplied = true; }
            if (sleepT >= 1.6f) sleepT = -1.0f;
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
            if (input.pressed(BTN_JUMP)) onPlaceAction(pn, 0);
            if (input.pressed(BTN_SPRINT)) onPlaceAction(pn, 1);
        }

        bool cut = storyCut || openPlace >= 0 || closedThisFrame || sleepT >= 0.0f;
        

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

        // Action: ghar se nikalo, ya gaadi me baitho/utro, ya jagah me jao
        if (!cut && input.pressed(BTN_ACTION)) {
            if (inside) {
                exitHome();
            } else if (drivingCar >= 0) {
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
                else if (nearPlace >= 0) {
                    if (isHomePlace(nearPlace)) enterHome();
                    else openPlace = nearPlace;
                }
            }
        }
        
        bool driving = drivingCar >= 0;
        const HomeBounds& hb = homeBounds();
        bool inHouse = hb.valid && !driving &&
                       player.pos().x > hb.minX && player.pos().x < hb.maxX &&
                       player.pos().z > hb.minZ && player.pos().z < hb.maxZ;     

        camera.update(dt, input);

        if (!cut) {
            if (driving) {
                Vehicle& c = cars[drivingCar];
                if (std::fabs(input.lookX()) < 0.0005f && std::fabs(c.speed()) > 2.0f) {
                    float target = c.yaw() + 3.14159265f;
                    camera.setYaw(camera.yaw() + wrapPi(target - camera.yaw()) * (1.0f - std::exp(-2.0f * dt)));
                }
            } else {
                player.update(dt, input, camera, inside ? interior.collision() : world.collision());
            }
        }

        for (int i = 0; i < kCars; i++) {
            cars[i].update(dt, input, (i == drivingCar) && !cut, world.collision(), world.halfSize());
        }

        Vec3 focus = driving ? cars[drivingCar].pos() : player.pos();
        if (driving) player.teleport(focus);
        camera.setTarget(focus);
        camera.distance += ((inHouse ? 3.0f : (driving ? 9.0f : 6.5f)) - camera.distance) * (1.0f - std::exp(-4.0f * dt));

        // Cutscene camera
        Vec3 ce, cf;
        if (story.cutsceneCamera(ce, cf)) camera.setOverride(ce, cf);
        else camera.clearOverride();
        
        camIn += ((inHouse ? 1.0f : 0.0f) - camIn) * (1.0f - std::exp(-6.0f * dt));
        if (camIn > 0.02f && !storyCut) {             // ghar ke andar camera kamre me hi rahe
            camera.clearOverride();
            Vec3 e0 = camera.eye(), f = camera.focus();
            Vec3 e1 = e0;
            e1.x = std::max(hb.minX + 0.4f, std::min(hb.maxX - 0.4f, e1.x));
            e1.z = std::max(hb.minZ + 0.4f, std::min(hb.maxZ - 0.4f, e1.z));
            e1.y = std::max(hb.floorY + 0.5f, std::min(hb.ceilY - 0.3f, e1.y));
            camera.setOverride(e0 + (e1 - e0) * camIn, f);
        }


        hudPos = focus;
        nearCar = false;
        if (!driving && !cut) {
            for (int i = 0; i < kCars; i++)
                if (length(cars[i].pos() - player.pos()) < 4.5f) nearCar = true;
        }
        world.update(dt);
        npcs.update(dt);
        lights.update(dt, camera.eye());
        markers.update(dt);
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
    }

         void render() {
        renderer.beginFrame();
        int gen = renderer.contextGeneration();
        if (shaders.ensure(gen)) {
            ensureInit();
            Mat4 vp = camera.viewProj(renderer.aspect());

            if (inside) {
                interior.draw(shaders, vp, camera.eye(), gen);
                player.draw(shaders, vp, gen);
            } else {
                lights.apply(shaders, hudPos, world.nightFactor());
                world.draw(shaders, camera, renderer.aspect(), gen);

                ViewFrustum fr;
                fr.set(vp);
                for (int i = 0; i < kCars; i++) {
                    if (i == drivingCar ||
                        fr.visible(cars[i].pos() + Vec3(0.0f, 1.0f, 0.0f), 3.5f, camera.eye(), 110.0f))
                        cars[i].draw(shaders, vp, gen);
                }
                Vec3 camFwd = normalize(camera.focus() - camera.eye());
                npcs.draw(shaders, vp, camera.eye(), camFwd, gen);
                if (drivingCar < 0) player.draw(shaders, vp, gen);
                lights.draw(shaders, vp, camera.eye(), camFwd, gen, world.nightFactor(),
                            world.lastAmbient(), world.lastSunColor());
                signals.draw(shaders, vp, camera.eye(), gen, world.lastAmbient(), world.lastSunColor(),
                             (float)lights.activeCount());
                markers.draw(shaders, vp, camera.eye(), gen, world.lastAmbient(), world.lastSunColor(),
                             (float)lights.activeCount());
                story.drawMarker(shaders, vp, gen);
            }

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
            hud.fade = fadeValue();
            hud.placeMsg = placeMsgT > 0.0f ? placeMsg.c_str() : "";
            hud.inside = inside;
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