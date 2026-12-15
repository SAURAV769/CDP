#include "World.h"
#include "ViewFrustum.h"
#include <algorithm>
#include <cmath>
#include <utility>

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

static unsigned hash3(int a, int b, int c) {
    unsigned h = ((unsigned)a * 73856093u) ^ ((unsigned)b * 19349663u) ^ ((unsigned)c * 83492791u);
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    h ^= h >> 15;
    return h;
}

static float rand01(int a, int b, int c) {
    return (float)(hash3(a, b, c) & 0xFFFFu) / 65535.0f;
}

static float smoothstep(float a, float b, float x) {
    float t = std::max(0.0f, std::min(1.0f, (x - a) / (b - a)));
    return t * t * (3.0f - 2.0f * t);
}

// Zameen ke samantar ek chaukor (upar se dekhne par CCW)
static void flat(MeshBuilder& b, float x0, float z0, float x1, float z1, float y, Vec3 c) {
    b.addQuad(Vec3(x0, y, z1), Vec3(x1, y, z1), Vec3(x1, y, z0), Vec3(x0, y, z0), c);
}

static const Vec3 kAsphalt(0.16f, 0.16f, 0.19f);
static const Vec3 kSidewalk(0.56f, 0.55f, 0.60f);
static const Vec3 kGrass(0.25f, 0.58f, 0.32f);
static const Vec3 kPath(0.85f, 0.78f, 0.62f);
static const Vec3 kWater(0.10f, 0.45f, 0.60f);
static const Vec3 kSand(0.84f, 0.76f, 0.55f);
static const Vec3 kDash(0.95f, 0.85f, 0.40f);
static const Vec3 kRoof(0.20f, 0.20f, 0.25f);
static const Vec3 kWindow(1.0f, 0.85f, 0.45f);

static const Vec3 kWalls[8] = {
    Vec3(0.95f, 0.55f, 0.72f), Vec3(0.35f, 0.80f, 0.82f),
    Vec3(0.96f, 0.86f, 0.70f), Vec3(0.62f, 0.50f, 0.88f),
    Vec3(0.98f, 0.60f, 0.45f), Vec3(0.60f, 0.90f, 0.75f),
    Vec3(0.50f, 0.70f, 0.95f), Vec3(0.98f, 0.85f, 0.45f)
};

static float roadLine(int k) {
    return (k - World::kBlocks * 0.5f) * World::kPitch;   // k = 0..kBlocks
}

static float blockCenter(int i) {
    return (i - (World::kBlocks - 1) * 0.5f) * World::kPitch;
}

// Low-poly palm tree (4 boxes = 48 triangles)
static void addPalm(MeshBuilder& b, Collision& col, float x, float z, float h) {
    const Vec3 trunk(0.45f, 0.30f, 0.20f);
    const Vec3 leafA(0.18f, 0.55f, 0.28f);
    const Vec3 leafB(0.14f, 0.48f, 0.30f);
    const Vec3 nut(0.35f, 0.28f, 0.15f);

    b.addBox(Vec3(x, h * 0.5f, z), Vec3(0.35f, h, 0.35f), trunk);
    b.addBox(Vec3(x, h + 0.10f, z), Vec3(3.6f, 0.16f, 0.7f), leafA);
    b.addBox(Vec3(x, h + 0.13f, z), Vec3(0.7f, 0.16f, 3.6f), leafB);
    b.addBox(Vec3(x, h - 0.15f, z), Vec3(0.8f, 0.5f, 0.8f), nut);
    col.addBox(Vec3(x, 0, z), 0.5f, h, 0.5f);
}

// ---------------------------------------------------------------------------
// Din-raat ke rang (keyframes, har ghante par interpolate hote hain)
// ---------------------------------------------------------------------------

struct Key { float h; Vec3 top, hor, sun, amb; };

static const Key kKeys[] = {
    //  hour   aasman upar              horizon              sun/moon light        ambient
    {  0.0f, Vec3(0.02f,0.03f,0.10f), Vec3(0.08f,0.08f,0.20f), Vec3(0.10f,0.12f,0.26f), Vec3(0.16f,0.17f,0.30f) },
    {  5.0f, Vec3(0.10f,0.10f,0.28f), Vec3(0.55f,0.35f,0.45f), Vec3(0.30f,0.22f,0.35f), Vec3(0.24f,0.22f,0.36f) },
    {  6.2f, Vec3(0.30f,0.35f,0.65f), Vec3(1.00f,0.60f,0.45f), Vec3(0.85f,0.55f,0.35f), Vec3(0.36f,0.34f,0.48f) },
    { 12.0f, Vec3(0.25f,0.50f,0.90f), Vec3(0.70f,0.85f,1.00f), Vec3(0.75f,0.70f,0.60f), Vec3(0.42f,0.45f,0.52f) },
    { 16.5f, Vec3(0.30f,0.45f,0.80f), Vec3(1.00f,0.80f,0.60f), Vec3(0.80f,0.62f,0.42f), Vec3(0.40f,0.40f,0.50f) },
    { 18.0f, Vec3(0.20f,0.15f,0.40f), Vec3(1.00f,0.50f,0.35f), Vec3(0.85f,0.50f,0.30f), Vec3(0.36f,0.30f,0.46f) },
    { 19.5f, Vec3(0.08f,0.07f,0.25f), Vec3(0.55f,0.25f,0.40f), Vec3(0.30f,0.20f,0.35f), Vec3(0.22f,0.20f,0.36f) },
    { 24.0f, Vec3(0.02f,0.03f,0.10f), Vec3(0.08f,0.08f,0.20f), Vec3(0.10f,0.12f,0.26f), Vec3(0.16f,0.17f,0.30f) },
};
static const int kKeyCount = (int)(sizeof(kKeys) / sizeof(kKeys[0]));

struct Lighting { Vec3 top, horizon, sun, ambient; };

static Vec3 mix3(Vec3 a, Vec3 b, float t) { return a + (b - a) * t; }

static Lighting lightingAt(float h) {
    int i = 0;
    while (i < kKeyCount - 2 && h >= kKeys[i + 1].h) i++;
    const Key& a = kKeys[i];
    const Key& b = kKeys[i + 1];
    float t = std::max(0.0f, std::min(1.0f, (h - a.h) / (b.h - a.h)));
    Lighting l;
    l.top = mix3(a.top, b.top, t);
    l.horizon = mix3(a.hor, b.hor, t);
    l.sun = mix3(a.sun, b.sun, t);
    l.ambient = mix3(a.amb, b.amb, t);
    return l;
}

// ---------------------------------------------------------------------------
// Frustum culling (camera ke bahar ke blocks draw nahi hote)
// ---------------------------------------------------------------------------

struct Frustum { float p[6][4]; };

static Frustum makeFrustum(const Mat4& m) {
    auto at = [&](int r, int c) { return m.m[c * 4 + r]; };
    Frustum f;
    int n = 0;
    for (int i = 0; i < 3; i++) {
        for (int s = -1; s <= 1; s += 2) {
            float a = at(3, 0) + s * at(i, 0);
            float b = at(3, 1) + s * at(i, 1);
            float c = at(3, 2) + s * at(i, 2);
            float d = at(3, 3) + s * at(i, 3);
            float l = std::sqrt(a * a + b * b + c * c);
            if (l > 1e-6f) { a /= l; b /= l; c /= l; d /= l; }
            f.p[n][0] = a; f.p[n][1] = b; f.p[n][2] = c; f.p[n][3] = d;
            n++;
        }
    }
    return f;
}

static bool sphereVisible(const Frustum& f, Vec3 c, float r) {
    for (int i = 0; i < 6; i++) {
        float d = f.p[i][0] * c.x + f.p[i][1] * c.y + f.p[i][2] * c.z + f.p[i][3];
        if (d < -r) return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
// World
// ---------------------------------------------------------------------------

void World::init() {
    if (inited_) return;
    inited_ = true;

    buildBase();
    chunks_.reserve(kBlocks * kBlocks + 64);
    for (int i = 0; i < kBlocks; i++)
        for (int j = 0; j < kBlocks; j++)
            buildBlock(i, j);
         
    buildLand();
}

void World::buildBase() {
    MeshBuilder b;
    const int N = kBlocks;
    const float R2 = kRoad * 0.5f;
    const float B2 = kBlock * 0.5f;

    // Samundar ... se // Bahar door tak zameen (pani baad me)
        flat(b, -900, -900, 900, 900, -0.1f, kSand);

    // Sadkein: vertical patti poori lambai me
    for (int k = 0; k <= N; k++) {
        float x = roadLine(k);
        flat(b, x - R2, -kHalf, x + R2, kHalf, 0.0f, kAsphalt);
    }
    // Horizontal patti sirf blocks ke beech (chaurahe par overlap nahi hota)
    for (int k = 0; k <= N; k++) {
        float z = roadLine(k);
        for (int i = 0; i < N; i++) {
            float cx = blockCenter(i);
            flat(b, cx - B2, z - R2, cx + B2, z + R2, 0.0f, kAsphalt);
        }
    }

    // Dashed lane lines (chaurahe ke andar nahi)
    auto nearIntersection = [&](float v) {
        for (int m = 0; m <= N; m++)
            if (std::fabs(v - roadLine(m)) < R2 + 1.5f) return true;
        return false;
    };
    for (int k = 0; k <= N; k++) {
        float line = roadLine(k);
        for (float t = -kHalf + 3.0f; t < kHalf; t += 6.0f) {
            if (nearIntersection(t)) continue;
            flat(b, line - 0.125f, t - 1.5f, line + 0.125f, t + 1.5f, 0.05f, kDash);   // vertical sadak
            flat(b, t - 1.5f, line - 0.125f, t + 1.5f, line + 0.125f, 0.05f, kDash);   // horizontal sadak
        }
    }

    base_.set(b);
}

void World::buildBlock(int i, int j) {
    const float cx = blockCenter(i);
    const float cz = blockCenter(j);
    const float hb = kBlock * 0.5f;

    MeshBuilder b;
    unsigned type = hash3(i, j, 7) % 8u;
    bool park = (type == 6u);
    flat(b, cx - hb, cz - hb, cx + hb, cz + hb, 0.0f, park ? kGrass : kSidewalk);

    // Beech ke blocks ooche (downtown), kinare ke neeche
    float dist = std::sqrt(cx * cx + cz * cz);
    float tall = std::max(0.0f, 1.0f - dist / kHalf);

    auto bld = [&](float x, float z, float w, float d, int k) {
        float h = 8.0f + tall * 30.0f + rand01(i, j, k) * 14.0f;
        Vec3 base(x, 0.0f, z);
        b.addBuilding(base, w, h, d, kWalls[hash3(i, j, k + 20) % 8u], kRoof, kWindow,
                      (int)(hash3(i, j, k) % 1000u));
        col_.addBox(base, w, h, d);
    };

    if (park) {
        // Rasta (cross) + andar ke palm trees
        flat(b, cx - 1.5f, cz - 15.0f, cx + 1.5f, cz + 15.0f, 0.03f, kPath);
        flat(b, cx - 15.0f, cz - 1.5f, cx + 15.0f, cz + 1.5f, 0.03f, kPath);
        const float pos[8][2] = {
            {-8, -8}, {8, -8}, {-8, 8}, {8, 8},
            {-13, -13}, {13, -13}, {-13, 13}, {13, 13}
        };
        for (int n = 0; n < 8; n++) {
            float h = 5.0f + rand01(i, j, 100 + n) * 2.5f;
            addPalm(b, col_, cx + pos[n][0], cz + pos[n][1], h);
        }
    } else {
        if (type <= 2u || type == 7u) {
            // 4 chhoti buildings
            bld(cx - 8.5f, cz - 8.5f, 13.0f, 13.0f, 0);
            bld(cx + 8.5f, cz - 8.5f, 13.0f, 13.0f, 1);
            bld(cx - 8.5f, cz + 8.5f, 13.0f, 13.0f, 2);
            bld(cx + 8.5f, cz + 8.5f, 13.0f, 13.0f, 3);
        } else if (type <= 4u) {
            // Ek bada tower
            bld(cx, cz, 26.0f, 26.0f, 0);
        } else {
            // Do lambi buildings
            if (hash3(i, j, 9) & 1u) {
                bld(cx - 8.5f, cz, 13.0f, 28.0f, 0);
                bld(cx + 8.5f, cz, 13.0f, 28.0f, 1);
            } else {
                bld(cx, cz - 8.5f, 28.0f, 13.0f, 0);
                bld(cx, cz + 8.5f, 28.0f, 13.0f, 1);
            }
        }

        // Footpath ke kinare palm trees
        const float s[2] = {-9.0f, 9.0f};
        int n = 0;
        for (int a = 0; a < 2; a++) {
            float h1 = 5.0f + rand01(i, j, 200 + n++) * 2.5f;
            float h2 = 5.0f + rand01(i, j, 200 + n++) * 2.5f;
            float h3 = 5.0f + rand01(i, j, 200 + n++) * 2.5f;
            float h4 = 5.0f + rand01(i, j, 200 + n++) * 2.5f;
            addPalm(b, col_, cx + s[a], cz - hb + 1.5f, h1);
            addPalm(b, col_, cx + s[a], cz + hb - 1.5f, h2);
            addPalm(b, col_, cx - hb + 1.5f, cz + s[a], h3);
            addPalm(b, col_, cx + hb - 1.5f, cz + s[a], h4);
        }
    }

    Chunk c;
    c.mesh.set(b);
    c.center = Vec3(cx, 25.0f, cz);
    c.radius = 48.0f;
    chunks_.push_back(std::move(c));
}
float World::nightFactor() const {
    float h = hours_;
    if (h >= 19.5f || h <= 5.0f) return 1.0f;
    if (h >= 18.0f) return (h - 18.0f) / 1.5f;       // 18:00 se 19:30 tak dheere jalti hain
    if (h < 6.5f) return 1.0f - (h - 5.0f) / 1.5f;   // 5:00 se 6:30 tak dheere bujhti hain
    return 0.0f;
}


void World::setHours(float h) {
    hours_ = std::fmod(h, 24.0f);
    if (hours_ < 0.0f) hours_ += 24.0f;
}

void World::update(float dt) {
    if (paused) return;
    hours_ += dt * 24.0f / dayLengthSec;
    if (hours_ >= 24.0f) hours_ -= 24.0f;
}

void World::draw(ShaderLib& sh, const Camera& cam, float aspect, int gen) {
    Lighting l = lightingAt(hours_);
    Mat4 vp = cam.viewProj(aspect);

    // Suraj ki disha: din me suraj, raat me chand (hamesha upar se roshni)
    float a = (hours_ - 6.0f) / 24.0f * 6.2831853f;
    Vec3 d = normalize(Vec3(std::cos(a), std::sin(a) + 0.15f, 0.35f));
    Vec3 toLight = (d.y >= 0.0f) ? d : d * -1.0f;
    // Suraj/chand kshitij ke paas ho to roshni dheere ghat jaye (bina jhatke ke badle)
    float k = 0.15f + 0.85f * smoothstep(0.0f, 0.3f, std::fabs(d.y));
    Vec3 sunColor = l.sun * k;
    lastAmbient_ = l.ambient;
    lastSun_ = sunColor;

    // Sky
    sh.drawSky(l.top, l.horizon);
    
    // Suraj: neeche aate hi bada aur laal-narangi, upar chhota aur safed-peela
    float sunStr = smoothstep(-0.04f, 0.03f, d.y);
    if (sunStr > 0.01f) {
        float low = 1.0f - smoothstep(0.0f, 0.45f, std::max(0.0f, d.y));
        Vec3 col = mix3(Vec3(1.0f, 0.97f, 0.85f), Vec3(1.0f, 0.45f, 0.20f), low);
        sh.drawSun(vp, cam.eye(), d, col * sunStr, 34.0f * (1.0f + 0.5f * low), 0.22f,
                   0.8f + 0.6f * low);
    }
    // Chand: raat me, suraj ke theek ulti taraf
    float moonStr = smoothstep(-0.04f, 0.03f, -d.y);
    if (moonStr > 0.01f) {
        sh.drawSun(vp, cam.eye(), d * -1.0f, Vec3(0.80f, 0.88f, 1.0f) * moonStr, 24.0f, 0.20f, 0.35f);
    }

    Shader& s = sh.world;
    s.use();
    s.setVec3("uCamPos", cam.eye());
    s.setVec3("uSunDir", toLight);
    s.setVec3("uSunColor", sunColor);
    s.setVec3("uAmbient", l.ambient);
    s.setVec3("uFogColor", l.horizon);
    s.setFloat("uFogStart", fogStart);
    s.setFloat("uFogEnd", fogEnd);

    Mat4 identity;
    s.setMat4("uMVP", vp);
    s.setMat4("uModel", identity);

    base_.draw(gen);

    ViewFrustum fr;
    fr.set(vp);
    Vec3 cp = cam.eye();
    for (Chunk& c : chunks_) {
        if (fr.visible(c.center, c.radius, cp, fogEnd)) c.mesh.draw(gen);
    }
}

// Shehar ke charon taraf zameen: andar ghaas + palm, sabse bahar ret ki patti
void World::buildLand() {
    const float T = 75.0f;
    const int n = (int)(2.0f * kLandHalf / T);      // 8 x 8 tiles

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            float x0 = -kLandHalf + i * T, x1 = x0 + T;
            float z0 = -kLandHalf + j * T, z1 = z0 + T;
            float cx = (x0 + x1) * 0.5f, cz = (z0 + z1) * 0.5f;

            if (std::fabs(cx) < kHalf && std::fabs(cz) < kHalf) continue;   // andar shehar hai

            bool sand = (i == 0 || j == 0 || i == n - 1 || j == n - 1);
            float v = 0.92f + 0.16f * rand01(i, j, 300);                    // halka rang farak
            Vec3 col = sand ? kSand * v : kGrass * v;

            MeshBuilder b;
            flat(b, x0, z0, x1, z1, 0.0f, col);

            int count = sand ? (int)(hash3(i, j, 310) % 3u) : 1 + (int)(hash3(i, j, 310) % 4u);
            for (int k = 0; k < count; k++) {
                float px = x0 + 8.0f + rand01(i, j, 320 + k) * (T - 16.0f);
                float pz = z0 + 8.0f + rand01(i, j, 340 + k) * (T - 16.0f);
                float h = 5.0f + rand01(i, j, 360 + k) * 3.0f;
                addPalm(b, col_, px, pz, h);
            }

            Chunk c;
            c.mesh.set(b);
            c.center = Vec3(cx, 5.0f, cz);
            c.radius = 60.0f;
            chunks_.push_back(std::move(c));
        }
    }
}

