#include "NPC.h"
#include "World.h"
#include "ViewFrustum.h"
#include "TrafficSignal.h"
#include <ctime>
#include "Log.h"
#include <algorithm>
#include <cmath>

static const float PI = 3.14159265f;

static const float kPoliceLightSpeed = 7.0f;

static PoliceLightState toggleLightState(PoliceLightState current, float& timer, float dt) {
    timer += dt * kPoliceLightSpeed;
    if (timer >= 1.0f) {
        timer -= 1.0f;
        return (current == PoliceLightState::BLUE_FLASH)
            ? PoliceLightState::RED_FLASH
            : PoliceLightState::BLUE_FLASH;
    }
    return (current == PoliceLightState::OFF) ? PoliceLightState::BLUE_FLASH : current;
}
static const int IX[4] = {0, 1, 0, -1};     // dir ke hisaab se chaurahe ka index badlav
static const int IZ[4] = {1, 0, -1, 0};
static const float kLane = 3.0f;            // sadak ki beech-line se lane ki doori
static const int kN = World::kBlocks;

static float lc(int k) { return (k - World::kBlocks * 0.5f) * World::kPitch; }
static float blockCenter(int i) { return (i - (World::kBlocks - 1) * 0.5f) * World::kPitch; }
static bool inRange(int a, int b) { return a >= 0 && a <= kN && b >= 0 && b <= kN; }

static float wrapPi(float a) {
    while (a > PI) a -= 2.0f * PI;
    while (a < -PI) a += 2.0f * PI;
    return a;
}

// Camera ke saamne aur paas hai to hi draw karo

float NPCSystem::rnd01() {
    rng_ = rng_ * 1664525u + 1013904223u;
    return (float)(rng_ >> 8) / 16777216.0f;
}

int NPCSystem::rndInt(int n) {
    int v = (int)(rnd01() * n);
    return v >= n ? n - 1 : v;
}

// ---------------------------------------------------------------------------
// Init
// ---------------------------------------------------------------------------

void NPCSystem::init(int pedCount, int carCount) {
    rng_ = (unsigned)std::time(nullptr) * 2654435761u + 12345u;    // har baar naya random
    const Vec3 shirts[6] = {
        Vec3(0.95f, 0.40f, 0.55f), Vec3(0.30f, 0.75f, 0.85f), Vec3(0.98f, 0.80f, 0.25f),
        Vec3(0.55f, 0.85f, 0.45f), Vec3(0.90f, 0.90f, 0.92f), Vec3(0.65f, 0.45f, 0.90f)
    };
    const Vec3 skins[3] = {
        Vec3(0.87f, 0.67f, 0.52f), Vec3(0.63f, 0.45f, 0.33f), Vec3(0.95f, 0.80f, 0.68f)
    };
    const Vec3 hairs[3] = {
        Vec3(0.12f, 0.08f, 0.06f), Vec3(0.35f, 0.22f, 0.10f), Vec3(0.75f, 0.65f, 0.35f)
    };
    const Vec3 pants[2] = { Vec3(0.15f, 0.17f, 0.30f), Vec3(0.65f, 0.58f, 0.42f) };

    for (int v = 0; v < 6; v++) {
        Vec3 shirt = shirts[v], skin = skins[v % 3], hair = hairs[(v + 1) % 3];
        MeshBuilder b;
        b.addBox(Vec3(0, 1.10f, 0), Vec3(0.50f, 0.60f, 0.28f), shirt);
        b.addBox(Vec3(0, 1.62f, 0), Vec3(0.30f, 0.30f, 0.30f), skin);
        b.addBox(Vec3(0, 1.80f, -0.01f), Vec3(0.33f, 0.08f, 0.33f), hair);
        for (int s = -1; s <= 1; s += 2) {
            b.addBox(Vec3(0.34f * s, 1.23f, 0), Vec3(0.14f, 0.30f, 0.16f), shirt);
            b.addBox(Vec3(0.34f * s, 0.97f, 0), Vec3(0.12f, 0.22f, 0.14f), skin);
        }
        bodies_[v].set(b);
    }
    for (int p = 0; p < 2; p++) {
        MeshBuilder l;
        l.addBox(Vec3(0, 0.45f, 0), Vec3(0.20f, 0.70f, 0.24f), pants[p]);
        l.addBox(Vec3(0, 0.05f, 0.03f), Vec3(0.22f, 0.10f, 0.30f), Vec3(0.95f, 0.95f, 0.95f));
        legs_[p].set(l);
    }

    // Police officer uniform: dark navy shirt, black belt, gold badge & epaulets, peaked cap, baton
    {
        const Vec3 navy(0.08f, 0.18f, 0.44f);
        const Vec3 navyDark(0.05f, 0.11f, 0.28f);
        const Vec3 black(0.07f, 0.07f, 0.09f);
        const Vec3 gold(0.96f, 0.80f, 0.18f);
        const Vec3 skin(0.84f, 0.64f, 0.48f);
        const Vec3 collar(0.92f, 0.94f, 0.98f);

        MeshBuilder pb;
        // Torso + collar + tie
        pb.addBox(Vec3(0, 1.12f, 0), Vec3(0.52f, 0.62f, 0.30f), navy);
        pb.addBox(Vec3(0, 1.40f, 0.04f), Vec3(0.24f, 0.08f, 0.26f), collar);
        pb.addBox(Vec3(0, 1.24f, 0.155f), Vec3(0.06f, 0.28f, 0.03f), navyDark);
        // Black belt + gold buckle
        pb.addBox(Vec3(0, 0.84f, 0), Vec3(0.54f, 0.09f, 0.32f), black);
        pb.addBox(Vec3(0, 0.84f, 0.165f), Vec3(0.11f, 0.08f, 0.03f), gold);
        // Gold badge (left chest) + pocket flap (right chest)
        pb.addBox(Vec3(-0.13f, 1.24f, 0.158f), Vec3(0.09f, 0.10f, 0.025f), gold);
        pb.addBox(Vec3(0.13f, 1.24f, 0.155f), Vec3(0.12f, 0.04f, 0.02f), navyDark);
        // Shoulder epaulets
        pb.addBox(Vec3(-0.23f, 1.43f, 0), Vec3(0.13f, 0.04f, 0.16f), gold);
        pb.addBox(Vec3(0.23f, 1.43f, 0), Vec3(0.13f, 0.04f, 0.16f), gold);
        // Arms (sleeves + skin hands)
        for (int s = -1; s <= 1; s += 2) {
            pb.addBox(Vec3(0.35f * s, 1.24f, 0), Vec3(0.15f, 0.32f, 0.17f), navy);
            pb.addBox(Vec3(0.35f * s, 0.97f, 0), Vec3(0.12f, 0.22f, 0.14f), skin);
        }
        // Police baton / lathi in right hand
        pb.addBox(Vec3(0.36f, 0.86f, 0.20f), Vec3(0.05f, 0.05f, 0.44f), black);
        // Head
        pb.addBox(Vec3(0, 1.63f, 0), Vec3(0.30f, 0.30f, 0.30f), skin);
        // Peaked police cap (navy crown + black band + black visor + gold emblem)
        pb.addBox(Vec3(0, 1.80f, 0), Vec3(0.34f, 0.07f, 0.34f), black);
        pb.addBox(Vec3(0, 1.88f, -0.01f), Vec3(0.38f, 0.10f, 0.38f), navyDark);
        pb.addBox(Vec3(0, 1.77f, 0.21f), Vec3(0.32f, 0.03f, 0.16f), black);
        pb.addBox(Vec3(0, 1.88f, 0.185f), Vec3(0.09f, 0.08f, 0.025f), gold);
        policeBody_.set(pb);

        // Dark navy police trousers + black boots
        MeshBuilder pl;
        pl.addBox(Vec3(0, 0.45f, 0), Vec3(0.21f, 0.70f, 0.25f), navyDark);
        pl.addBox(Vec3(0, 0.05f, 0.03f), Vec3(0.23f, 0.11f, 0.32f), black);
        policeLegs_.set(pl);

        // Flashing beacon markers (above cap when chasing)
        MeshBuilder lr;
        lr.addBox(Vec3(0, 2.08f, 0), Vec3(0.18f, 0.09f, 0.18f), Vec3(1.0f, 0.12f, 0.12f));
        policeLightRed_.set(lr);

        MeshBuilder lb;
        lb.addBox(Vec3(0, 2.08f, 0), Vec3(0.18f, 0.09f, 0.18f), Vec3(0.15f, 0.55f, 1.0f));
        policeLightBlue_.set(lb);
    }

    // Log: footpath par ghoomte hue
    const float h = World::kBlock * 0.5f - 0.6f;
    peds_.clear();
    for (int i = 0; i < pedCount; i++) {
        Ped p;
        p.bi = rndInt(kN);
        p.bj = rndInt(kN);
        p.s = rnd01() * 8.0f * h;
        p.sign = rnd01() < 0.5f ? 1 : -1;
        p.speed = 1.2f + rnd01() * 0.8f;
        p.variant = rndInt(6);
        p.phase = rnd01() * 6.28f;
        p.patrol = true;
        // Pick a random destination block pair for initial patrol target
        int tx = rndInt(kN + 1), ty = rndInt(kN);
        int bx = rndInt(kN + 1), by = rndInt(kN);
        p.patrolTo = Vec3(blockCenter(bx) + kLane * (bx % 2 == 0 ? 1 : -1), 0.0f, blockCenter(by));
        Vec3 f;
        pedPose(p, p.pos, f);
        p.yaw = std::atan2(f.x, f.z);
        peds_.push_back(p);
    }

    // Traffic
    cars_.clear();
    cars_.resize(carCount);
    for (Car& c : cars_) spawnCar(c);
}

// ---------------------------------------------------------------------------
// Pedestrians
// ---------------------------------------------------------------------------

void NPCSystem::pedPose(const Ped& p, Vec3& pos, Vec3& fwd) const {
    const float h = World::kBlock * 0.5f - 0.6f;
    const float L = 8.0f * h;
    float t = std::fmod(p.s, L);
    if (t < 0.0f) t += L;
    int side = std::min(3, (int)(t / (2.0f * h)));
    float u = t - side * 2.0f * h;

    float ox = 0, oz = 0, fx = 0, fz = 0;
    switch (side) {
        case 0: ox = -h + u; oz = -h;     fx = 1;  fz = 0;  break;
        case 1: ox = h;      oz = -h + u; fx = 0;  fz = 1;  break;
        case 2: ox = h - u;  oz = h;      fx = -1; fz = 0;  break;
        default: ox = -h;    oz = h - u;  fx = 0;  fz = -1; break;
    }
    pos = Vec3(blockCenter(p.bi) + ox, 0.0f, blockCenter(p.bj) + oz);
    fwd = Vec3(fx * p.sign, 0.0f, fz * p.sign);
}

// ---------------------------------------------------------------------------
// Traffic
// ---------------------------------------------------------------------------

void NPCSystem::spawnCar(Car& c) {
    const Vec3 palette[8] = {
        Vec3(0.90f, 0.15f, 0.25f), Vec3(0.10f, 0.75f, 0.80f), Vec3(0.98f, 0.82f, 0.15f),
        Vec3(0.95f, 0.45f, 0.70f), Vec3(0.92f, 0.92f, 0.95f), Vec3(0.55f, 0.35f, 0.90f),
        Vec3(0.25f, 0.65f, 0.35f), Vec3(0.95f, 0.55f, 0.15f)
    };

    for (int attempt = 0; attempt < 8; attempt++) {
        c.dir = rndInt(4);
        int a = rndInt(kN + 1);     // kaun si sadak
        int m = rndInt(kN);         // kaun sa hissa (do chaurahon ke beech)
        float along = 12.0f + rnd01() * 20.0f;
        switch (c.dir) {
            case 0: c.pos = Vec3(lc(a) - kLane, 0, lc(m) + along);     c.tx = a;     c.tz = m + 1; break;
            case 1: c.pos = Vec3(lc(m) + along, 0, lc(a) + kLane);     c.tx = m + 1; c.tz = a;     break;
            case 2: c.pos = Vec3(lc(a) + kLane, 0, lc(m + 1) - along); c.tx = a;     c.tz = m;     break;
            default: c.pos = Vec3(lc(m + 1) - along, 0, lc(a) - kLane); c.tx = m;    c.tz = a;     break;
        }
        // Player ke shuruaati chaurahe se thoda door
        if (std::sqrt(c.pos.x * c.pos.x + c.pos.z * c.pos.z) > 30.0f) break;
    }

    c.yaw = c.dir * PI * 0.5f;
    c.speed = 0.0f;
    c.cruise = 9.0f + rnd01() * 4.0f;
    c.steer = 0.0f;
    c.turning = false;
    c.turned = 0.0f;
    c.v.init(c.pos, c.yaw, palette[rndInt(8)]);
    pickPlan(c);
}

void NPCSystem::pickPlan(Car& c) {
    int ld = (c.dir + 1) % 4;
    int rd = (c.dir + 3) % 4;
    float ws = inRange(c.tx + IX[c.dir], c.tz + IZ[c.dir]) ? 0.55f : 0.0f;
    float wl = inRange(c.tx + IX[ld], c.tz + IZ[ld]) ? 0.20f : 0.0f;
    float wr = inRange(c.tx + IX[rd], c.tz + IZ[rd]) ? 0.25f : 0.0f;
    float total = ws + wl + wr;
    if (total <= 0.0f) { c.plan = 0; return; }

    float r = rnd01() * total;
    if (r < ws) c.plan = 0;
    else if (r < ws + wl) c.plan = 1;
    else c.plan = 2;
}

void NPCSystem::finishTurn(Car& c) {
    int nd = (c.plan == 2) ? (c.dir + 3) % 4 : (c.dir + 1) % 4;
    Vec3 C(lc(c.tx), 0, lc(c.tz));

    c.yaw = nd * PI * 0.5f;                       // exact disha
    if (nd == 0 || nd == 2) c.pos.x = C.x + (nd == 0 ? -kLane : kLane);   // lane par snap
    else                    c.pos.z = C.z + (nd == 1 ? kLane : -kLane);

    c.dir = nd;
    c.tx += IX[nd];
    c.tz += IZ[nd];
    c.turning = false;
    pickPlan(c);
}

void NPCSystem::stepCar(Car& c, float dt) {
    c.v.tick(dt);
    if (c.v.wrecked()) {                                      // kharab gaadi: ruk jao
        c.speed *= std::exp(-3.0f * dt);
        Vec3 wf(std::sin(c.yaw), 0.0f, std::cos(c.yaw));
        c.pos = c.pos + wf * (c.speed * dt);
        c.v.setPose(c.pos, c.yaw, c.speed, c.steer, dt);
        return;
    }
    float targetSpeed = c.cruise;
    float targetSteer = 0.0f;

    if (!c.turning) {
        Vec3 f(std::sin(c.yaw), 0, std::cos(c.yaw));
        Vec3 right(-f.z, 0, f.x);
        Vec3 C(lc(c.tx), 0, lc(c.tz));
        float remaining = dot(C - c.pos, f);       // chaurahe ke beech tak kitna bacha

        // Aage usi lane me gaadi ho to uski speed se milao
        for (const Car& o : cars_) {
            if (&o == &c || o.dir != c.dir || o.turning) continue;
            Vec3 d = o.pos - c.pos;
            float ahead = dot(d, f);
            float lat = std::fabs(dot(d, right));
            if (ahead > 0.0f && ahead < 16.0f && lat < 1.6f) {
                float allowed = std::max(0.0f, o.speed * 0.9f + (ahead - 8.0f) * 0.8f);
                targetSpeed = std::min(targetSpeed, allowed);
            }
        }
        
        if (c.plan != 0 && remaining < 22.0f) targetSpeed = std::min(targetSpeed, 6.5f);
        
        // Traffic light: laal/peele par stop-line (chaurahe ke beech se ~8.5 m pehle) par ruko
        if (signals_) {
            int axis = (c.dir % 2 == 0) ? 0 : 1;               // dir 0,2 = Z ki disha, dir 1,3 = X ki
            int st = signals_->state(c.tx, c.tz, axis);
            const float stopDist = 8.5f;
            if (st != 0 && remaining > stopDist) {
                float room = remaining - stopDist;
                bool go = (st == 1) && (room < c.speed * c.speed / 12.0f);   // peele par rukna mushkil: nikal jao
                if (!go) targetSpeed = std::min(targetSpeed, room < 0.4f ? 0.0f : room * 1.2f);
            }
        }        
        
        // Chaurahe par: andar koi aur gaadi ho to stop-line par ruko
        if (remaining > 8.0f && remaining < 24.0f && mustYield(c))
            targetSpeed = std::min(targetSpeed, std::max(0.0f, (remaining - 8.0f) * 0.7f));
            
        // Atki hui gaadi: thoda peeche lo
        if (c.recover > 0.0f) {
            c.recover -= dt;
            targetSpeed = -3.0f;
        }
                    
        float k = (targetSpeed < c.speed) ? 4.0f : 1.5f;
        c.speed += (targetSpeed - c.speed) * (1.0f - std::exp(-k * dt));
        c.pos = c.pos + f * (c.speed * dt);
        // Lane par wapas khichao (atke ya peeche hat'te waqt nahi, warna dubara tree me ghusegi)
        float laneErr;
        if (c.dir == 0 || c.dir == 2) laneErr = lc(c.tx) + (c.dir == 0 ? -kLane : kLane) - c.pos.x;
        else                          laneErr = lc(c.tz) + (c.dir == 1 ? kLane : -kLane) - c.pos.z;
        float laneK = (c.recover > 0.0f || c.stuck > 0.2f) ? 0.0f : 1.0f - std::exp(-2.0f * dt);
        if (c.dir == 0 || c.dir == 2) c.pos.x += laneErr * laneK;
        else                          c.pos.z += laneErr * laneK;

        // Bahut der se lane se bahut door: seedha lane par bhej do
        if (std::fabs(laneErr) > 4.0f) {
            c.offLane += dt;
            if (c.offLane > 3.0f) snapToLane(c);
        } else {
            c.offLane = 0.0f;
        }        

        if (c.plan == 0) {
            if (remaining <= 0.0f) {               // seedha nikal gayi
                c.tx += IX[c.dir];
                c.tz += IZ[c.dir];
                pickPlan(c);
            }
        } else if (remaining <= (c.plan == 2 ? 7.0f : 6.0f)) {
            c.turning = true;                      // mudna shuru
            c.turned = 0.0f;
        }
    } else {
        float R = (c.plan == 2) ? 4.0f : 9.0f;     // right tight, left bada
        c.speed += (6.0f - c.speed) * (1.0f - std::exp(-3.0f * dt));

        float dy = c.speed / R * dt;
        if (c.turned + dy > PI * 0.5f) dy = PI * 0.5f - c.turned;
        c.yaw += (c.plan == 2 ? -dy : dy);         // right = yaw ghatta hai
        c.turned += dy;

        Vec3 f2(std::sin(c.yaw), 0, std::cos(c.yaw));
        c.pos = c.pos + f2 * (c.speed * dt);
        targetSteer = (c.plan == 2) ? 0.45f : -0.45f;

        if (c.turned >= PI * 0.5f - 1e-4f) finishTurn(c);
        
    }
    // Imaarat/ped se takkar: kisi ke dhakke se bhi andar na ghuse
    if (world_) {
        Vec3 fw(std::sin(c.yaw), 0.0f, std::cos(c.yaw));
        const float offs[3] = {1.4f, 0.0f, -1.4f};
        bool hitWall = false;
        for (int pass = 0; pass < 2; pass++) {
            for (int n = 0; n < 3; n++) {
                Vec3 q = c.pos + fw * offs[n];
                Vec3 before = q;
                if (world_->resolveCircle(q, 1.05f, 1.5f)) {
                    c.pos = c.pos + (q - before);
                    hitWall = true;
                }
            }
        }
        if (hitWall) {
            c.v.addImpact(c.speed);                           // deewar se takkar ki chot
            c.speed *= 0.6f;
            c.stuck += dt;
        } else {
            c.stuck = std::max(0.0f, c.stuck - 2.0f * dt);
            if (c.speed > 3.0f) c.tries = 0;
        }
        if (!c.turning && c.stuck > 0.8f && c.recover <= 0.0f) {
            c.stuck = 0.0f;
            c.tries++;
            if (c.tries >= 3) snapToLane(c);        // 3 baar peeche hat'ke bhi na nikli
            else c.recover = 1.6f;                  // peeche lo
        }
    }
    
    c.steer += (targetSteer - c.steer) * (1.0f - std::exp(-8.0f * dt));
    c.v.setPose(c.pos, c.yaw, c.speed, c.steer, dt);
}

// ---------------------------------------------------------------------------
// Update / Draw
// ---------------------------------------------------------------------------

void NPCSystem::update(float dt) {
    // Rukavat: player/khadi gaadiyon ke gol + traffic ki gaadiyon ke gol
    std::vector<Vec3> blk = extra_;
    blk.push_back(playerPos_);
    for (const Car& c : cars_) {
        Vec3 cf(std::sin(c.yaw), 0.0f, std::cos(c.yaw));
        blk.push_back(c.pos + cf * 1.4f);
        blk.push_back(c.pos);
        blk.push_back(c.pos - cf * 1.4f);
    }

    // Random patrol destinations for pedestrians
    static const float kPatrolRadius = 1.0f;

    for (Ped& p : peds_) {
        if (p.hurtT > 0.0f) p.hurtT -= dt;

        Vec3 f;

        if (p.knockT > 0.0f) {
            // Gira hua: udta hua, phir padha hua, phir uthta hua
            p.knockT -= dt;
            p.knockAge += dt;
            p.pos = p.pos + p.kvel * dt;
            p.kvel = p.kvel * std::exp(-3.0f * dt);

            p.fall = std::min(1.0f, p.knockAge / 0.3f) *
                     std::min(1.0f, std::max(0.0f, p.knockT) / 1.2f);
            float hop = (p.knockAge < 0.6f) ? 0.5f * std::sin(p.knockAge / 0.6f * PI) : 0.0f;
            p.pos.y = hop + 0.16f * p.fall;
            keepOut(p);
            continue;
        }

        // Behoshi se uthe: aadhi jaan, warna dheere dheere theek
        if (p.hp <= 0.0f) p.hp = p.maxHp * 0.5f;
        else if (p.hp < p.maxHp && p.hurtT <= 0.0f) p.hp = std::min(p.maxHp, p.hp + 4.0f * dt);

        Vec3 targetDir(0, 0, 0);

        if (p.patrol) {
            // Random patrolling: move towards patrolTo destination
            Vec3 d = p.patrolTo - p.pos;
            d.y = 0.0f;
            float dist = length(d);

            if (p.pause > 0.0f) {
                p.pause -= dt;
                targetDir = Vec3(0, 0, 0);
            } else if (dist < kPatrolRadius) {
                // Destination reached: wait briefly, then pick new random target
                p.pause = 1.5f + rnd01() * 2.5f;
                int tx = rndInt(kN + 1), ty = rndInt(kN);
                int bx = rndInt(kN + 1), by = rndInt(kN);
                p.patrolTo = Vec3(blockCenter(bx) + kLane * (bx % 2 == 0 ? 1 : -1),
                                  0.0f, blockCenter(by));
                targetDir = Vec3(0, 0, 0);
            } else {
                targetDir = d * (1.0f / dist);
                p.phase += p.speed * dt * 2.6f;
            }

            Vec3 ahead = p.pos + targetDir * 1.1f;
            bool blocked = false;
            for (const Vec3& b : blk) {
                Vec3 dd = ahead - b;
                dd.y = 0.0f;
                if (length(dd) < 1.45f) { blocked = true; break; }
            }
            if (blocked) {
                targetDir = Vec3(0, 0, 0);
                p.pause += dt * 0.5f; // slow down when blocked
            } else {
                p.pos = p.pos + targetDir * p.speed * dt;
                p.off = Vec3(0, 0, 0);
                p.fall = 0.0f;
            }

            if (length(targetDir) > 1e-4f)
                p.yaw += wrapPi(std::atan2(targetDir.x, targetDir.z) - p.yaw) * (1.0f - std::exp(-8.0f * dt));
        } else {
            // Original path-following mode
            pedPose(p, p.pos, f);
            Vec3 ahead = p.pos + f * 1.1f;
            bool blocked = false;
            for (const Vec3& b : blk) {
                Vec3 d = ahead - b;
                d.y = 0.0f;
                if (length(d) < 1.45f) { blocked = true; break; }
            }
            if (blocked) {
                p.wait += dt;
                if (p.wait > 4.0f) { p.sign = -p.sign; p.wait = 0.0f; }
            } else {
                p.wait = 0.0f;
                p.s += p.sign * p.speed * dt;
                p.phase += p.speed * dt * 2.6f;
            }

            pedPose(p, p.pos, f);
            p.off = p.off * std::exp(-2.5f * dt);
            p.fall = 0.0f;
            p.pos = p.pos + p.off;

            float target = std::atan2(f.x, f.z);
            p.yaw += wrapPi(target - p.yaw) * (1.0f - std::exp(-8.0f * dt));
        }

        keepOut(p);

        // --- NPC-NPC collision: push apart if too close ---
        const float minD = 0.7f;
        for (Ped& q : peds_) {
            if (&q == &p || q.knockT > 0.0f || p.knockT > 0.0f) continue;
            Vec3 dd = p.pos - q.pos;
            dd.y = 0.0f;
            float d = length(dd);
            if (d < minD) {
                Vec3 n = (d > 1e-3f) ? dd * (1.0f / d) : Vec3(1.0f, 0.0f, 0.0f);
                float pen = minD - d;
                p.pos = p.pos + n * (pen * 0.6f);
                q.pos = q.pos - n * (pen * 0.4f);
                p.off = p.off + n * (pen * 0.2f);
                q.off = q.off - n * (pen * 0.2f);
                keepOut(p);
                keepOut(q);
            }
        }
    }

    for (Car& c : cars_) {                                    // traffic ki gaadiyon ko takkar ki chot
        float imp = c.v.takeImpact();
        if (imp * 3.6f >= Vehicle::kDamageMinKmh)
            c.v.damage((imp - 4.0f) * Vehicle::kDamageScale);
    }
    for (Car& c : cars_) stepCar(c, dt);
    // Traffic ki gaadiyan ek doosre ke andar se na guzrein
    auto sync = [](Car& c) { c.pos = c.v.pos(); c.speed = std::max(0.0f, c.v.speed()); };
    for (size_t i = 0; i < cars_.size(); i++) {
        for (size_t j = i + 1; j < cars_.size(); j++) {
            if (cars_[i].v.collideWith(cars_[j].v)) {
                sync(cars_[i]);
                sync(cars_[j]);
            }
        }
    }
    
    // Traffic ki gaadiyon se bhi takkar
    for (const Car& c : cars_)
        checkHits(c.pos, Vec3(std::sin(c.yaw), 0.0f, std::cos(c.yaw)), c.speed);

    // Karmchari: tahalna aur paas aane par player ki taraf dekhna
    for (Staff& st : staff_) {
        if (st.hurtT > 0.0f) st.hurtT -= dt;
        if (st.knockT > 0.0f) {                               // gira hua: tahalna band
            st.knockT -= dt;
            st.fall = std::min(1.0f, (st.knockTotal - st.knockT) / 0.3f) *
                      std::min(1.0f, std::max(0.0f, st.knockT) / 1.2f);
            if (st.knockT <= 0.0f && st.hp <= 0.0f) st.hp = st.maxHp * 0.5f;
            continue;
        }
        st.fall = 0.0f;
        if (st.hp < st.maxHp && st.hurtT <= 0.0f) st.hp = std::min(st.maxHp, st.hp + 4.0f * dt);
        if (st.s.patrol) {
            Vec3 tgt = st.toB ? st.s.patrolTo : st.s.pos;
            Vec3 d = tgt - st.pos;
            d.y = 0.0f;
            float dist = length(d);
            if (st.pause > 0.0f) {
                st.pause -= dt;
            } else if (dist < 0.1f) {
                st.toB = !st.toB;
                st.pause = 2.0f;                      // kinare par ruk kar saamaan dekhta hai
            } else {
                Vec3 dir = d * (1.0f / dist);
                float step = std::min(dist, 0.8f * dt);
                st.pos = st.pos + dir * step;
                st.phase += 0.8f * dt * 2.6f;
                st.yaw += wrapPi(std::atan2(dir.x, dir.z) - st.yaw) * (1.0f - std::exp(-8.0f * dt));
            }
        }
        if (st.s.lookAtPlayer) {
            Vec3 d = playerPos_ - st.pos;
            d.y = 0.0f;
            float dist = length(d);
            if (dist < 6.0f && dist > 0.01f)
                st.yaw += wrapPi(std::atan2(d.x, d.z) - st.yaw) * (1.0f - std::exp(-4.0f * dt));
        }
    }

    // Police wanted system + chase/attack AI
    bool anyCopNear = false;
    if (wantedLevel_ > 0) {
        dispatchTimer_ -= dt;
        int wantCount = std::min(1 + wantedLevel_, 5);
        int activeClose = 0;
        for (const PolicePed& cop : policePeds_) {
            Vec3 d = focusPos_ - cop.pos;
            d.y = 0.0f;
            float dist = length(d);
            if (dist < 42.0f) activeClose++;
            if (dist < 16.0f && cop.knockT <= 0.0f) anyCopNear = true;
        }
        if (dispatchTimer_ <= 0.0f && (activeClose < wantCount)) {
            spawnPoliceNear(focusPos_, wantCount - activeClose);
            dispatchTimer_ = 4.0f;
        }
        if (!anyCopNear) {
            wantedTimer_ -= dt;
            if (wantedTimer_ <= 0.0f) {
                clearWanted();
            }
        } else {
            wantedTimer_ = std::max(wantedTimer_, 15.0f + 5.0f * wantedLevel_);
        }
    }

    for (size_t i = 0; i < policePeds_.size(); ) {
        PolicePed& cop = policePeds_[i];
        if (cop.hurtT > 0.0f) cop.hurtT -= dt;
        if (cop.attackCd > 0.0f) cop.attackCd -= dt;

        if (cop.knockT > 0.0f) {
            cop.knockT -= dt;
            cop.knockAge += dt;
            cop.pos = cop.pos + cop.kvel * dt;
            cop.kvel = cop.kvel * std::exp(-3.0f * dt);
            cop.fall = std::min(1.0f, cop.knockAge / 0.3f) *
                       std::min(1.0f, std::max(0.0f, cop.knockT) / 1.2f);
            float hop = (cop.knockAge < 0.6f) ? 0.5f * std::sin(cop.knockAge / 0.6f * PI) : 0.0f;
            cop.pos.y = hop + 0.16f * cop.fall;
            keepOutPolice(cop);
            if (cop.knockT <= 0.0f) {
                cop.pos.y = groundFn ? groundFn(cop.pos.x, cop.pos.z) : 0.0f;
                cop.fall = 0.0f;
                if (cop.hp <= 0.0f) cop.hp = cop.maxHp * 0.6f;
            }
            ++i;
            continue;
        }

        cop.pos.y = groundFn ? groundFn(cop.pos.x, cop.pos.z) : 0.0f;
        cop.fall = 0.0f;
        if (cop.hp < cop.maxHp && cop.hurtT <= 0.0f)
            cop.hp = std::min(cop.maxHp, cop.hp + 4.0f * dt);

        if (wantedLevel_ > 0) {
            cop.isArmed = true;
            cop.lightState = toggleLightState(cop.lightState, cop.lightTimer, dt);
            Vec3 d = focusPos_ - cop.pos;
            d.y = 0.0f;
            float dist = length(d);
            if (dist > 0.01f) {
                Vec3 dir = d * (1.0f / dist);
                cop.yaw += wrapPi(std::atan2(dir.x, dir.z) - cop.yaw) * (1.0f - std::exp(-10.0f * dt));
                if (dist > 1.35f) {
                    float spd = 3.2f + 0.35f * wantedLevel_;
                    cop.pos = cop.pos + dir * (spd * dt);
                    cop.phase += spd * dt * 2.6f;
                    keepOutPolice(cop);
                }
                if (dist < 2.2f && cop.attackCd <= 0.0f) {
                    policeDamage_ += 10.0f + 2.0f * wantedLevel_;
                    cop.attackCd = 1.0f;
                    wantedTimer_ = std::max(wantedTimer_, 20.0f + 5.0f * wantedLevel_);
                }
            }
        } else {
            cop.isArmed = false;
            cop.lightState = PoliceLightState::OFF;
            cop.lightTimer = 0.0f;
            if (cop.dispatched) {
                Vec3 d = focusPos_ - cop.pos;
                d.y = 0.0f;
                if (length(d) > 35.0f) {
                    policePeds_.erase(policePeds_.begin() + (long)i);
                    continue;
                }
            }
            // Return slowly toward home post when calm
            Vec3 dh = cop.home - cop.pos;
            dh.y = 0.0f;
            float hd = length(dh);
            if (hd > 1.0f) {
                Vec3 dir = dh * (1.0f / hd);
                cop.pos = cop.pos + dir * (1.4f * dt);
                cop.phase += 1.4f * dt * 2.6f;
                cop.yaw += wrapPi(std::atan2(dir.x, dir.z) - cop.yaw) * (1.0f - std::exp(-6.0f * dt));
                keepOutPolice(cop);
            }
        }
        ++i;
    }
}
void NPCSystem::draw(ShaderLib& sh, const Mat4& vp, Vec3 camPos, Vec3 camFwd, int gen) {
    auto drawMesh = [&](Mesh& m, const Mat4& model) {
        sh.world.setMat4("uMVP", vp * model);
        sh.world.setMat4("uModel", model);
        m.draw(gen);
    };
        ViewFrustum fr;
    fr.set(vp);

      for (Ped& p : peds_) {
                if (!fr.visible(p.pos + Vec3(0.0f, 1.0f, 0.0f), 2.5f, camPos, cullDistance)) continue;
        if (occluded && occluded(p.pos + Vec3(-0.6f, 0.0f, -0.6f), p.pos + Vec3(0.6f, 1.9f, 0.6f))) continue;

        // fall = 0 khada, 1 = aage ki taraf muh ke bal zameen par
        Mat4 base = Mat4::translate(p.pos) * Mat4::rotateY(p.yaw)
                  * Mat4::rotateX(p.fall * 1.5708f);
        drawMesh(bodies_[p.variant], base);

        float swing = (p.fall > 0.001f) ? 0.0f : std::sin(p.phase) * 0.7f;
        Mesh& leg = legs_[p.variant & 1];
        for (int s = -1; s <= 1; s += 2) {
            float ang = (s < 0) ? swing : -swing;
            Mat4 m = base * Mat4::translate(Vec3(0.14f * s, 0, 0))
                   * Mat4::translate(Vec3(0, 0.80f, 0)) * Mat4::rotateX(ang)
                   * Mat4::translate(Vec3(0, -0.80f, 0));
            drawMesh(leg, m);
        }
    }

    for (Car& c : cars_) {
                if (!fr.visible(c.pos + Vec3(0.0f, 1.0f, 0.0f), 3.5f, camPos, cullDistance + 25.0f)) continue;
        if (occluded && occluded(c.pos + Vec3(-2.3f, 0.0f, -2.3f), c.pos + Vec3(2.3f, 2.0f, 2.3f))) continue;
        c.v.draw(sh, vp, gen);
    }
}

void NPCSystem::collideWith(Vehicle& other) {
    for (Car& c : cars_) {
        if (c.v.collideWith(other)) {
            c.pos = c.v.pos();                       // asli state me wapas likho
            c.speed = std::max(0.0f, c.v.speed());   // traffic ulti nahi chalti
        }
    }
}

bool NPCSystem::pushOut(Vec3& p, float radius) const {
    bool moved = false;
    for (const Car& c : cars_) moved |= c.v.pushOut(p, radius);
    return moved;
}

// Gaadi ke 3 gol (aage, beech, peeche) se paidal log takrate hain
void NPCSystem::checkHits(Vec3 vpos, Vec3 vfwd, float vspeed, bool isPlayerCar) {
    bool fast = std::fabs(vspeed) >= 2.5f;
    Vec3 c[3] = { vpos + vfwd * 1.4f, vpos, vpos - vfwd * 1.4f };

    for (Ped& p : peds_) {
        if (p.knockT > 0.0f) continue;                  // pehle se gira hua
        for (int k = 0; k < 3; k++) {
            Vec3 d = p.pos - c[k];
            d.y = 0.0f;
            float dist = length(d);
            if (dist >= 1.4f) continue;                 // gaadi 1.05 + insaan 0.35

            Vec3 away = (dist > 1e-3f) ? d * (1.0f / dist) : vfwd;

            if (!fast) {
                // Dheeri gaadi: girao mat, bas bahar dhakel do
                float pen = 1.4f - dist;
                p.off = p.off + away * pen;
                p.pos = p.pos + away * pen;
                keepOut(p);
                break;
            }

            Vec3 v = vfwd * (vspeed * 0.9f) + away * 3.0f;
            float sp = length(v);
            if (sp > 14.0f) v = v * (14.0f / sp);

            p.kvel = v;
            p.hp -= (std::fabs(vspeed) - 2.0f) * 9.0f;                 // jaan ghati
            if (p.hp < 0.0f) p.hp = 0.0f;
            p.hurtT = 6.0f;
            p.knockT = (p.hp <= 0.0f) ? 12.0f : 3.5f;                  // jaan khatam: 12 sec behosh
            p.knockAge = 0.0f;
            p.yaw = std::atan2(v.x, v.z);                              // udte hue usi taraf muh
            if (isPlayerCar) addWanted(p.hp <= 0.0f ? 2 : 1);
            break;
        }
    }

    // Dukaan ke karmchari (agar gaadi andar aa jaye)
    if (fast) {
        for (Staff& st : staff_) {
            if (st.knockT > 0.0f) continue;
            for (int k = 0; k < 3; k++) {
                Vec3 d = st.pos - c[k];
                d.y = 0.0f;
                if (length(d) >= 1.4f) continue;
                st.hp -= (std::fabs(vspeed) - 2.0f) * 9.0f;
                st.hurtT = 6.0f;
                if (st.hp <= 0.0f) { st.hp = 0.0f; st.knockTotal = st.knockT = 12.0f; }
                else               { st.knockTotal = st.knockT = 2.0f; }  // halka dhakka: gir kar uthta hai
                if (isPlayerCar) addWanted(st.hp <= 0.0f ? 2 : 1);
                break;
            }
        }
        // Police officers hit by cars
        for (PolicePed& cop : policePeds_) {
            if (cop.knockT > 0.0f) continue;
            for (int k = 0; k < 3; k++) {
                Vec3 d = cop.pos - c[k];
                d.y = 0.0f;
                float dist = length(d);
                if (dist >= 1.4f) continue;
                Vec3 away = (dist > 1e-3f) ? d * (1.0f / dist) : vfwd;
                Vec3 v = vfwd * (vspeed * 0.9f) + away * 3.0f;
                float sp = length(v);
                if (sp > 14.0f) v = v * (14.0f / sp);
                cop.kvel = v;
                cop.hp -= (std::fabs(vspeed) - 2.0f) * 9.0f;
                if (cop.hp < 0.0f) cop.hp = 0.0f;
                cop.hurtT = 6.0f;
                cop.knockT = (cop.hp <= 0.0f) ? 10.0f : 3.0f;
                cop.knockAge = 0.0f;
                cop.yaw = std::atan2(v.x, v.z);
                if (isPlayerCar) {
                    if (wantedLevel_ < 2) wantedLevel_ = 2;
                    addWanted(1);
                }
                break;
            }
        }
    }
}

void NPCSystem::hitByVehicles(const Vehicle* v, int n) {
    extra_.clear();
    for (int i = 0; i < n; i++) {
        Vec3 f = v[i].forward();
        extra_.push_back(v[i].pos() + f * 1.4f);        // log in par ruk jaate hain
        extra_.push_back(v[i].pos());
        extra_.push_back(v[i].pos() - f * 1.4f);
        checkHits(v[i].pos(), f, v[i].speed(), true);
    }
}
    // Kya is gaadi ko chaurahe par kisi aur ko pehle jaane dena chahiye?
bool NPCSystem::mustYield(const Car& c) const {
    Vec3 C(lc(c.tx), 0.0f, lc(c.tz));
    for (const Car& o : cars_) {
        if (&o == &c) continue;
        if (o.dir == c.dir) continue;                                // ek hi disha me: koi dikkat nahi
        if (o.dir == (c.dir + 2) % 4 && c.plan != 1 && o.plan != 1) continue;   // aamne-saamne, dono seedhe/right

        Vec3 d = o.pos - C;
        bool inZone = std::fabs(d.x) < 7.0f && std::fabs(d.z) < 7.0f;   // chaurahe ke andar
        if (inZone) return true;

        bool sameTarget = (o.tx == c.tx && o.tz == c.tz);
        if (sameTarget && length(d) < 20.0f && &o < &c) return true;    // pehle aane wala / kam number wala
    }
    return false;
}

// Player aur paidal log ek doosre ke andar se nahi guzar sakte
bool NPCSystem::pushOutPeds(Vec3& p, float radius) {
    bool moved = false;
    const float minD = radius + 0.35f;
    for (Ped& q : peds_) {
        if (q.knockT > 0.0f) continue;                 // gira hua
        Vec3 d = p - q.pos;
        d.y = 0.0f;
        float dist = length(d);
        if (dist >= minD) continue;

        Vec3 n = (dist > 1e-3f) ? d * (1.0f / dist) : Vec3(1.0f, 0.0f, 0.0f);
        float pen = minD - dist;
        p = p + n * (pen * 0.6f);                      // player zyada hat'ta hai
        q.off = q.off - n * (pen * 0.4f);              // ped thoda khisakta hai
        q.pos = q.pos - n * (pen * 0.4f);
        keepOut(q);
        moved = true;
    }
    for (const Staff& st : staff_) {
        Vec3 d = p - st.pos;
        d.y = 0.0f;
        float dist = length(d);
        if (dist >= minD) continue;
        Vec3 n = (dist > 1e-3f) ? d * (1.0f / dist) : Vec3(1.0f, 0.0f, 0.0f);
        p = p + n * (minD - dist);
        moved = true;
    }
    for (PolicePed& cop : policePeds_) {
        if (cop.knockT > 0.0f) continue;
        Vec3 d = p - cop.pos;
        d.y = 0.0f;
        float dist = length(d);
        if (dist >= minD) continue;
        Vec3 n = (dist > 1e-3f) ? d * (1.0f / dist) : Vec3(1.0f, 0.0f, 0.0f);
        float pen = minD - dist;
        p = p + n * (pen * 0.6f);
        cop.pos = cop.pos - n * (pen * 0.4f);
        keepOutPolice(cop);
        moved = true;
    }
    return moved;

}

// Dhakke se hata hua insaan imaarat/palm ke andar ya duniya ke bahar na jaye
void NPCSystem::keepOut(Ped& p) {
        if (!world_) { LOGE("NPC keepOut: world_ NULL (setCollision nahi hua)"); return; }
    Vec3 before = p.pos;
    Vec3 q = p.pos;
    q.y = 0.0f;
    if (world_) world_->resolveCircle(q, 0.35f, 1.8f);
    const float lim = World::kHalf - 0.5f;
    q.x = std::max(-lim, std::min(lim, q.x));
    q.z = std::max(-lim, std::min(lim, q.z));

    float dx = q.x - before.x, dz = q.z - before.z;
    if (dx != 0.0f || dz != 0.0f) {
        p.off.x += dx;
        p.off.z += dz;
        p.pos.x += dx;
        p.pos.z += dz;
        bounce(p, dx, dz);          // deewar se takraya, speed gir gayi
    }
}

// Koi (x, z) point imaarat/palm ke andar hai?
static bool pointInBoxes(const Collision* col, float x, float z, float margin) {
    return col->pointInside(x, z, margin);
}

void NPCSystem::enforceBounds() {
    static bool warned = false;
    if (!world_) {
        if (!warned) { LOGE("NPC enforceBounds: world_ NULL (setCollision nahi hua)"); warned = true; }
        return;
    }

    const float lim = World::kLandHalf - 0.5f;

    for (Ped& p : peds_) {
        Vec3 q = p.pos;
        q.y = 0.0f;

        // 1) Paon imaarat/palm se bahar
        for (int i = 0; i < 4; i++) world_->resolveCircle(q, 0.35f, 1.8f);

        // 2) Gira hua insaan: lait hua sharir (sir tak 1.75 m) bhi andar na ghuse.
        //    Andar jaye to insaan peeche khisak jata hai.
        if (p.knockT > 0.0f && p.fall > 0.3f) {
            Vec3 dir(std::sin(p.yaw), 0.0f, std::cos(p.yaw));
            for (int it = 0; it < 24; it++) {
                Vec3 head = q + dir * (1.75f * p.fall);
                Vec3 mid  = q + dir * (0.90f * p.fall);
                if (!pointInBoxes(world_, head.x, head.z, 0.15f) &&
                    !pointInBoxes(world_, mid.x, mid.z, 0.15f)) break;
                q = q - dir * 0.1f;
            }
            for (int i = 0; i < 2; i++) world_->resolveCircle(q, 0.35f, 1.8f);
        }

        q.x = std::max(-lim, std::min(lim, q.x));
        q.z = std::max(-lim, std::min(lim, q.z));

        // 3) Itne par bhi paon imaarat ke andar? To seedha footpath par wapas bhej do
        if (pointInBoxes(world_, q.x, q.z, 0.1f)) {
            Vec3 base, f;
            pedPose(p, base, f);
            p.off = Vec3(0.0f, 0.0f, 0.0f);
            p.kvel = Vec3(0.0f, 0.0f, 0.0f);
            p.pos = base;
            continue;
        }

        float dx = q.x - p.pos.x, dz = q.z - p.pos.z;
        if (dx != 0.0f || dz != 0.0f) {
            p.off.x += dx;
            p.off.z += dz;
            p.pos.x += dx;
            p.pos.z += dz;
            bounce(p, dx, dz);
        }
    }
    for (PolicePed& cop : policePeds_) keepOutPolice(cop);
}

void NPCSystem::keepOutPolice(PolicePed& cop) {
    if (!world_) return;
    Vec3 q = cop.pos;
    q.y = 0.0f;
    for (int i = 0; i < 3; i++) world_->resolveCircle(q, 0.38f, 1.8f);
    const float lim = World::kLandHalf - 0.5f;
    q.x = std::max(-lim, std::min(lim, q.x));
    q.z = std::max(-lim, std::min(lim, q.z));
    cop.pos.x = q.x;
    cop.pos.z = q.z;
}

// Sabse paas ke block ke hisaab se sadak ki taraf ki disha (block ke centre se bahar ki taraf)
static Vec3 roadDir(Vec3 p) {
    const int Nb = World::kBlocks;
    const float P = World::kPitch;
    int i = (int)std::floor(p.x / P + (Nb - 1) * 0.5f + 0.5f);
    int j = (int)std::floor(p.z / P + (Nb - 1) * 0.5f + 0.5f);
    i = std::max(0, std::min(Nb - 1, i));
    j = std::max(0, std::min(Nb - 1, j));
    float dx = p.x - blockCenter(i);
    float dz = p.z - blockCenter(j);
    if (std::fabs(dx) > std::fabs(dz)) return Vec3(dx >= 0.0f ? 1.0f : -1.0f, 0.0f, 0.0f);
    return Vec3(0.0f, 0.0f, dz >= 0.0f ? 1.0f : -1.0f);
}

void NPCSystem::bounce(Ped& p, float dx, float dz) {
    float len = std::sqrt(dx * dx + dz * dz);
    if (len < 1e-5f) return;

    if (p.knockT <= 0.0f) {                  // gira hua nahi: pehle jaisa, bas speed gir jaye
        p.kvel = p.kvel * 0.3f;
        return;
    }

    Vec3 n(dx / len, 0.0f, dz / len);        // deewar/tane se bahar ki disha
    float vn = dot(p.kvel, n);
    if (vn < 0.0f) p.kvel = p.kvel - n * (1.7f * vn);              // takra kar palat (uchhal)

    Vec3 t(-n.z, 0.0f, n.x);                                        // tane ke bagal se nikalna
    float side = (dot(p.kvel, t) >= 0.0f) ? 1.0f : -1.0f;
    p.kvel = p.kvel + roadDir(p.pos) * 7.0f + t * (side * 2.5f);    // sadak ki taraf phenko

    float sp = length(p.kvel);
    if (sp > 11.0f) p.kvel = p.kvel * (11.0f / sp);
}

// Gaadi ko seedha apni lane par laa do (atke hone par aakhri upay)
void NPCSystem::snapToLane(Car& c) {
    if (c.dir == 0 || c.dir == 2) c.pos.x = lc(c.tx) + (c.dir == 0 ? -kLane : kLane);
    else                          c.pos.z = lc(c.tz) + (c.dir == 1 ? kLane : -kLane);
    c.yaw = c.dir * PI * 0.5f;
    c.speed = 1.0f;
    c.stuck = 0.0f;
    c.recover = 0.0f;
    c.offLane = 0.0f;
    c.tries = 0;
}

float NPCSystem::vehicleHitSpeed(Vec3 p, float radius) const {
    float best = 0.0f;
    for (const Car& c : cars_) best = std::max(best, c.v.impactOn(p, radius));
    return best;
}

void NPCSystem::addStaff(const std::vector<StaffSpec>& specs) {
    staff_.clear();
    for (const StaffSpec& sp : specs) {
        Staff st;
        st.s = sp;
        st.pos = sp.pos;
        st.yaw = sp.yaw;
        staff_.push_back(st);
    }
}

void NPCSystem::addWanted(int amount) {
    if (amount <= 0) return;
    bool wasCalm = (wantedLevel_ == 0);
    wantedLevel_ = std::min(5, wantedLevel_ + amount);
    wantedTimer_ = 25.0f + 5.0f * wantedLevel_;
    if (wasCalm || dispatchTimer_ <= 0.0f) {
        int wantCount = std::min(1 + wantedLevel_, 5);
        int close = 0;
        for (const PolicePed& cop : policePeds_) {
            Vec3 d = focusPos_ - cop.pos;
            d.y = 0.0f;
            if (length(d) < 30.0f) close++;
        }
        if (close < wantCount) spawnPoliceNear(focusPos_, wantCount - close);
        dispatchTimer_ = 3.5f;
    }
}

void NPCSystem::clearWanted() {
    wantedLevel_ = 0;
    wantedTimer_ = 0.0f;
    dispatchTimer_ = 0.0f;
    policeDamage_ = 0.0f;
    for (size_t i = 0; i < policePeds_.size(); ) {
        if (policePeds_[i].dispatched) policePeds_.erase(policePeds_.begin() + (long)i);
        else {
            policePeds_[i].lightState = PoliceLightState::OFF;
            policePeds_[i].isArmed = false;
            ++i;
        }
    }
}

float NPCSystem::takePoliceDamage() {
    float d = policeDamage_;
    policeDamage_ = 0.0f;
    return d;
}

void NPCSystem::spawnPoliceNear(Vec3 target, int count) {
    if ((int)policePeds_.size() >= 12) return;
    const float lim = World::kLandHalf - 2.0f;
    for (int i = 0; i < count && (int)policePeds_.size() < 12; i++) {
        Vec3 sp = target;
        for (int attempt = 0; attempt < 12; attempt++) {
            float ang = rnd01() * 2.0f * PI;
            float dist = 16.0f + rnd01() * 12.0f;
            Vec3 cand(target.x + std::cos(ang) * dist, 0.0f, target.z + std::sin(ang) * dist);
            cand.x = std::max(-lim, std::min(lim, cand.x));
            cand.z = std::max(-lim, std::min(lim, cand.z));
            if (!world_ || !world_->pointInside(cand.x, cand.z, 0.8f)) {
                sp = cand;
                break;
            }
        }
        PolicePed cop;
        cop.pos = sp;
        cop.home = sp;
        Vec3 d = target - sp;
        cop.yaw = std::atan2(d.x, d.z);
        cop.fwd = Vec3(std::sin(cop.yaw), 0.0f, std::cos(cop.yaw));
        cop.isArmed = true;
        cop.lightState = (i % 2 == 0) ? PoliceLightState::RED_FLASH : PoliceLightState::BLUE_FLASH;
        cop.dispatched = true;
        policePeds_.push_back(cop);
    }
}

void NPCSystem::addPolice(const std::vector<Vec3>& positions) {
    policePeds_.clear();
    for (const Vec3& pos : positions) {
        PolicePed cop;
        cop.pos = pos;
        cop.home = pos;
        cop.yaw = 0.0f;
        cop.fwd = Vec3(0, 0, 1);
        policePeds_.push_back(cop);
    }
}

void NPCSystem::drawPolice(ShaderLib& sh, const Mat4& vp, Vec3 camPos, int gen) {
    ViewFrustum fr;
    fr.set(vp);
    Shader& s = sh.world;
    s.use();

    for (const PolicePed& cop : policePeds_) {
        if (!fr.visible(cop.pos + Vec3(0.0f, 1.0f, 0.0f), 2.5f, camPos, cullDistance)) continue;
        if (occluded && occluded(cop.pos + Vec3(-0.6f, 0.0f, -0.6f), cop.pos + Vec3(0.6f, 2.1f, 0.6f))) continue;

        auto dm = [&](Mesh& m, const Mat4& model) {
            s.setMat4("uMVP", vp * model);
            s.setMat4("uModel", model);
            m.draw(gen);
        };

        Mat4 base = Mat4::translate(cop.pos) * Mat4::rotateY(cop.yaw) * Mat4::rotateX(cop.fall * 1.5708f);
        dm(policeBody_, base);

        float swing = (cop.fall > 0.001f) ? 0.0f : std::sin(cop.phase) * 0.7f;
        for (int sg = -1; sg <= 1; sg += 2) {
            float ang = (sg < 0) ? swing : -swing;
            Mat4 m = base * Mat4::translate(Vec3(0.14f * sg, 0, 0))
                   * Mat4::translate(Vec3(0, 0.80f, 0)) * Mat4::rotateX(ang)
                   * Mat4::translate(Vec3(0, -0.80f, 0));
            dm(policeLegs_, m);
        }

        if (cop.lightState == PoliceLightState::RED_FLASH) {
            dm(policeLightRed_, base);
        } else if (cop.lightState == PoliceLightState::BLUE_FLASH) {
            dm(policeLightBlue_, base);
        }
    }
}

void NPCSystem::drawStaff(ShaderLib& sh, const Mat4& vp, Vec3 camPos, int gen,
                          Vec3 restoreAmbient, Vec3 restoreSun) {
    ViewFrustum fr;
    fr.set(vp);
    Shader& s = sh.world;
    s.use();

    auto drawOne = [&](const Staff& st) {
        auto dm = [&](Mesh& m, const Mat4& model) {
            s.setMat4("uMVP", vp * model);
            s.setMat4("uModel", model);
            m.draw(gen);
        };
        Mat4 base = Mat4::translate(st.pos) * Mat4::rotateY(st.yaw) * Mat4::rotateX(st.fall * 1.5708f);
        dm(bodies_[st.s.variant % 6], base);

        float swing = (st.fall < 0.001f && st.s.patrol && st.pause <= 0.0f) ? std::sin(st.phase) * 0.7f : 0.0f;
        Mesh& leg = legs_[st.s.variant & 1];
        for (int sg = -1; sg <= 1; sg += 2) {
            float ang = (sg < 0) ? swing : -swing;
            Mat4 m = base * Mat4::translate(Vec3(0.14f * sg, 0, 0))
                   * Mat4::translate(Vec3(0, 0.80f, 0)) * Mat4::rotateX(ang)
                   * Mat4::translate(Vec3(0, -0.80f, 0));
            dm(leg, m);
        }
    };

    // Bahar wale (bahar ki roshni jaisi jo abhi set hai)
    for (const Staff& st : staff_) {
        if (st.s.indoor) continue;
        if (!fr.visible(st.pos + Vec3(0.0f, 1.0f, 0.0f), 2.5f, camPos, 70.0f)) continue;
        if (occluded && occluded(st.pos + Vec3(-0.6f, 0.0f, -0.6f), st.pos + Vec3(0.6f, 1.9f, 0.6f))) continue;
        drawOne(st);
    }

    // Andar wale: andar ki garam roshni
    s.setVec3("uAmbient", Vec3(0.85f, 0.80f, 0.72f));
    s.setVec3("uSunColor", Vec3(0.22f, 0.20f, 0.17f));
    for (const Staff& st : staff_) {
        if (!st.s.indoor) continue;
        if (!fr.visible(st.pos + Vec3(0.0f, 1.0f, 0.0f), 2.5f, camPos, 70.0f)) continue;
        if (occluded && occluded(st.pos + Vec3(-0.6f, 0.0f, -0.6f), st.pos + Vec3(0.6f, 1.9f, 0.6f))) continue;
        drawOne(st);
    }
    s.setVec3("uAmbient", restoreAmbient);
    s.setVec3("uSunColor", restoreSun);
}

void NPCSystem::collectBars(Vec3 camPos, std::vector<HpBar>& out) const {
    for (const Ped& p : peds_) {
        if (p.hurtT <= 0.0f && p.knockT <= 0.0f) continue;
        if (length(p.pos - camPos) > 28.0f) continue;
        float a = p.knockT > 0.0f ? 1.0f : std::min(1.0f, p.hurtT);
        out.push_back({p.pos + Vec3(0.0f, p.fall > 0.5f ? 0.9f : 2.2f, 0.0f),
                       std::max(0.0f, p.hp) / p.maxHp, a, 1.0f});
    }
    for (const Staff& st : staff_) {
        if (st.hurtT <= 0.0f && st.knockT <= 0.0f) continue;
        if (length(st.pos - camPos) > 28.0f) continue;
        float a = st.knockT > 0.0f ? 1.0f : std::min(1.0f, st.hurtT);
        out.push_back({st.pos + Vec3(0.0f, st.fall > 0.5f ? 0.9f : 2.2f, 0.0f),
                       std::max(0.0f, st.hp) / st.maxHp, a, 1.0f});
    }
    for (const PolicePed& cop : policePeds_) {
        if (cop.hurtT <= 0.0f && cop.knockT <= 0.0f) continue;
        if (length(cop.pos - camPos) > 28.0f) continue;
        float a = cop.knockT > 0.0f ? 1.0f : std::min(1.0f, cop.hurtT);
        out.push_back({cop.pos + Vec3(0.0f, cop.fall > 0.5f ? 0.9f : 2.3f, 0.0f),
                       std::max(0.0f, cop.hp) / cop.maxHp, a, 1.0f});
    }
    for (const Car& c : cars_) {
        if (c.v.hurtAge() <= 0.0f) continue;
        if (length(c.pos - camPos) > 45.0f) continue;
        out.push_back({c.pos + Vec3(0.0f, 2.6f, 0.0f), c.v.hpFrac(), std::min(1.0f, c.v.hurtAge()), 2.4f});
    }
}


