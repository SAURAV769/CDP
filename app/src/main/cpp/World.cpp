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


// Khaas block: 0 = aam, 1 = Police, 2 = Hospital, 3 = Car Store, 4 = Health & Supply, 5 = Gun Store 1
static int specialBlock(int i, int j) {
    if (i == 3 && j == 2) return 1;       // block (24, -24)
    if (i == 1 && j == 4) return 2;       // block (-72, 72)
    if (i == 4 && j == 1) return 3;       // block (72, -72)
    if (i == 1 && j == 1) return 4;       // block (-72, -72)
    if (i == 5 && j == 4) return 5;       // block (120, 72)
    return 0;
}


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

// Low-poly palm tree (4 boxes = 48 triangles). gy = zameen ki unchai wahan.
static void addPalm(MeshBuilder& b, Collision& col, float x, float z, float h, float gy = 0.0f) {
    const Vec3 trunk(0.45f, 0.30f, 0.20f);
    const Vec3 leafA(0.18f, 0.55f, 0.28f);
    const Vec3 leafB(0.14f, 0.48f, 0.30f);
    const Vec3 nut(0.35f, 0.28f, 0.15f);

    b.addBox(Vec3(x, gy + h * 0.5f, z), Vec3(0.35f, h, 0.35f), trunk);
    b.addBox(Vec3(x, gy + h + 0.10f, z), Vec3(3.6f, 0.16f, 0.7f), leafA);
    b.addBox(Vec3(x, gy + h + 0.13f, z), Vec3(0.7f, 0.16f, 3.6f), leafB);
    b.addBox(Vec3(x, gy + h - 0.15f, z), Vec3(0.8f, 0.5f, 0.8f), nut);
    col.addBox(Vec3(x, gy, z), 0.5f, h, 0.5f);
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
         
    // Bahar ki sadkein aur samtal jagahein (buildLand se pehle banani zaroori hain)
    addRoad(true, 48.0f, -228.0f, -150.0f, -150.0f);     // paschim: Gun Store 2
    addRoad(true, 96.0f, 150.0f, 228.0f, 150.0f);        // purab: Player ka ghar
    addPad(gunStore2Pos().x, gunStore2Pos().z, 24.0f, 40.0f);
    addPad(homePos().x, homePos().z, 26.0f, 44.0f);

    buildLand();
    buildRoads();
    buildSites();

    // Bade thos dabbe (imaarat) jo occlusion me parda banenge
    occluders_.clear();
    for (const AABB& b : col_.boxes()) {
        float w = b.mx.x - b.mn.x, h = b.mx.y - b.mn.y, d = b.mx.z - b.mn.z;
        if (w >= 6.0f && d >= 6.0f && h >= 6.0f) occluders_.push_back(b);
    }
}

void World::buildBase() {
    MeshBuilder b;
    const int N = kBlocks;
    const float R2 = kRoad * 0.5f;
    const float B2 = kBlock * 0.5f;

    // Samundar ... se // Bahar door tak zameen (pani baad me)
        flat(b, -900, -900, 900, 900, -0.5f, kSand);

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
    MeshBuilder ind;               // andar ki cheezein (dukaan jaisi imaaraton ke liye)
    float maxH = 9.0f;             // is block ki sabse ooonchi cheez (occlusion box ke liye)
    bool hasInd = false;
    unsigned type = hash3(i, j, 7) % 8u;
    int sp = specialBlock(i, j);
    if (sp != 0) maxH = 16.0f;
    bool park = (type == 6u) && sp == 0;
    flat(b, cx - hb, cz - hb, cx + hb, cz + hb, 0.0f, park ? kGrass : kSidewalk);

    // Beech ke blocks ooche (downtown), kinare ke neeche
    float dist = std::sqrt(cx * cx + cz * cz);
    float tall = std::max(0.0f, 1.0f - dist / kHalf);

    auto bld = [&](float x, float z, float w, float d, int k) {
        float h = 8.0f + tall * 30.0f + rand01(i, j, k) * 14.0f;
        maxH = std::max(maxH, h);
        Vec3 base(x, 0.0f, z);
        b.addBuilding(base, w, h, d, kWalls[hash3(i, j, k + 20) % 8u], kRoof, kWindow,
                      (int)(hash3(i, j, k) % 1000u));
        col_.addBox(base, w, h, d);
    };

            if (sp == 1) {
                buildPoliceStation(b, col_, cx, cz, places_);
            } else if (sp == 2) {
                buildHospital(b, col_, cx, cz, places_);
            }else if (sp == 3) {
                buildCarStore(b, col_, cx, cz, places_, staff_);
            } else if (sp == 4) {
                buildHealthSupply(b, ind, col_, cx, cz, places_, staff_);
                hasInd = true;
            }else if (sp == 5) {
                buildGunStore1(b, ind, col_, cx, cz, places_, staff_);
                hasInd = true;
            }else if (park) {
            }else {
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
    if (hasInd) {
        c.indoor.set(ind);
        c.hasIndoor = true;
    }
    c.center = Vec3(cx, 25.0f, cz);
    c.radius = 48.0f;
    c.bmin = Vec3(cx - 18.0f, -1.0f, cz - 18.0f);
    c.bmax = Vec3(cx + 18.0f, maxH + 2.0f, cz + 18.0f);
    c.hasBox = true;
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

void World::draw(ShaderLib& sh, const Camera& cam, float aspect, int gen, const Camera* cullCam) {
    Lighting l = lightingAt(hours_);
    Mat4 vp = cam.viewProj(aspect);

    // Culling kis camera se: debug me asli camera se, warna isi camera se
    const Camera& cc = cullCam ? *cullCam : cam;
    Mat4 cvp = cc.cullViewProj(aspect);
    Vec3 cp = cc.eye();

    // Suraj ki disha: din me suraj, raat me chand (hamesha upar se roshni)
    float a = (hours_ - 6.0f) / 24.0f * 6.2831853f;
    Vec3 d = normalize(Vec3(std::cos(a), std::sin(a) + 0.15f, 0.35f));
    Vec3 toLight = (d.y >= 0.0f) ? d : d * -1.0f;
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
    s.setFloat("uFogStart", cullCam ? 5000.0f : fogStart);        // debug camera me dhundh nahi
    s.setFloat("uFogEnd", cullCam ? 6000.0f : fogEnd);

    Mat4 identity;
    s.setMat4("uMVP", vp);
    s.setMat4("uModel", identity);
    // Andar ho to pehle andar ka kamra draw karo: phir bahar ki duniya ke pixel depth test se ruk jate hain
    const bool camIndoor = indoorAt(cam.eye());
    if (camIndoor) {
        s.setVec3("uAmbient", Vec3(0.85f, 0.80f, 0.72f));
        s.setVec3("uSunColor", Vec3(0.22f, 0.20f, 0.17f));
        s.setFloat("uLCount", 0.0f);                       // andar street light ki roshni nahi
        for (Chunk& c : chunks_) {
            if (!c.hasIndoor) continue;
            if (length(c.center - cp) > 60.0f) continue;
            c.indoor.draw(gen);
        }
        s.setVec3("uAmbient", l.ambient);
        s.setVec3("uSunColor", sunColor);
        s.setFloat("uLCount", lightCount);
    }
    
    base_.draw(gen);

    ViewFrustum fr;
    fr.set(cvp, cc.focus());

    // Occlusion: paas ke bade dabbe parda banao
    if (occlusionEnabled) {
        occ_.begin(cvp, cc.nearZ);
        for (const AABB& o : occluders_) {
            Vec3 c = (o.mn + o.mx) * 0.5f;
            if (length(c - cp) > 170.0f) continue;
            occ_.addOccluder(o.mn, o.mx);
        }
    }

    statDrawn = statFrustum = statOcc = statFar = 0;
    statObjTested = statObjOcc = 0;
    if (recordDebug) dbgChunks.clear();

    for (Chunk& c : chunks_) {
        bool far, inView;
        if (c.hasBox) {
            // Dabbe tak camera ki sabse kam doori, aur sateek dabba test
            float dx = std::max(std::max(c.bmin.x - cp.x, 0.0f), cp.x - c.bmax.x);
            float dy = std::max(std::max(c.bmin.y - cp.y, 0.0f), cp.y - c.bmax.y);
            float dz = std::max(std::max(c.bmin.z - cp.z, 0.0f), cp.z - c.bmax.z);
            far = std::sqrt(dx * dx + dy * dy + dz * dz) > drawDistance;
            inView = !far && fr.box(c.bmin, c.bmax);
        } else {
            far = length(c.center - cp) - c.radius > drawDistance;
            inView = fr.visible(c.center, c.radius, cp, drawDistance);
        }

        int state = 0;                                           // 0 draw
        if (!inView) {
            state = far ? 3 : 1;                                 // 3 door, 1 frustum/peeche
        } else if (occlusionEnabled && c.hasBox && occ_.isOccluded(c.bmin, c.bmax)) {
            state = 2;                                           // imaarat ke peeche
        }
        c.visible = (state == 0);
        if (state == 0) { c.mesh.draw(gen); statDrawn++; }
        else if (state == 1) statFrustum++;
        else if (state == 2) statOcc++;
        else statFar++;
        if (recordDebug && c.hasBox) dbgChunks.push_back({c.bmin, c.bmax, state});
    }

    // Bahar se dekhne par: andar ki cheezein (pehle draw nahi hui thi)
    if (!camIndoor) {
        s.setFloat("uLCount", 0.0f);                       // andar street light ki roshni nahi
        for (Chunk& c : chunks_) {
            if (!c.hasIndoor || !c.visible) continue;
            if (length(c.center - cp) > 60.0f) continue;
            s.setVec3("uAmbient", Vec3(0.85f, 0.80f, 0.72f));
            s.setVec3("uSunColor", Vec3(0.22f, 0.20f, 0.17f));
            c.indoor.draw(gen);
        }
        s.setFloat("uLCount", lightCount);
    }
    s.setVec3("uAmbient", l.ambient);                      // baaki cheezon ke liye wapas
    s.setVec3("uSunColor", sunColor);
}

// Shehar ke charon taraf zameen: halki dhalaan (heightfield), ghaas + palm, sabse bahar ret
void World::buildLand() {
    const float T = 75.0f;
    const int n = (int)(2.0f * kLandHalf / T);      // 8 x 8 tiles
    const int S = 6;                                 // har tile 6 x 6 chhote chaukor
    const float q = T / S;

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            float x0 = -kLandHalf + i * T;
            float z0 = -kLandHalf + j * T;
            float cx = x0 + T * 0.5f, cz = z0 + T * 0.5f;

            if (std::fabs(cx) < kHalf && std::fabs(cz) < kHalf) continue;   // andar shehar hai

            MeshBuilder b;
            for (int a = 0; a < S; a++) {
                for (int c = 0; c < S; c++) {
                    float xa = x0 + a * q, xb = xa + q;
                    float za = z0 + c * q, zb = za + q;
                    float h00 = heightMesh(xa, za), h10 = heightMesh(xb, za);
                    float h11 = heightMesh(xb, zb), h01 = heightMesh(xa, zb);         
                    float mx = (xa + xb) * 0.5f, mz = (za + zb) * 0.5f;
                    bool sand = std::max(std::fabs(mx), std::fabs(mz)) > 268.0f;
                    float v = 0.90f + 0.20f * rand01(i * S + a, j * S + c, 300);   // halka rang farak
                    Vec3 col = (sand ? kSand : kGrass) * v;

                    b.addQuad(Vec3(xa, h01, zb), Vec3(xb, h11, zb),
                              Vec3(xb, h10, za), Vec3(xa, h00, za), col);
                }
            }

            bool sandTile = std::max(std::fabs(cx), std::fabs(cz)) > 268.0f;
            int count = sandTile ? (int)(hash3(i, j, 310) % 3u) : 1 + (int)(hash3(i, j, 310) % 4u);
            for (int k = 0; k < count; k++) {
                float px = x0 + 8.0f + rand01(i, j, 320 + k) * (T - 16.0f);
                float pz = z0 + 8.0f + rand01(i, j, 340 + k) * (T - 16.0f);
                if (insidePad(px, pz, 3.0f)) continue;           // imaarat ki jagah par ped nahi
                float h = 5.0f + rand01(i, j, 360 + k) * 3.0f;
                addPalm(b, col_, px, pz, h, groundHeight(px, pz));
            }

            Chunk c;
            c.mesh.set(b);
            c.center = Vec3(cx, 5.0f, cz);
            c.radius = 65.0f;
            c.bmin = Vec3(x0, -3.0f, z0);
            c.bmax = Vec3(x0 + T, 26.0f, z0 + T);
            c.hasBox = true;
            chunks_.push_back(std::move(c));
        }
    }
}

// ---------------------------------------------------------------------------
// Zameen ki unchai
// ---------------------------------------------------------------------------

float World::terrainBase(float x, float z) const {
    float ax = std::fabs(x), az = std::fabs(z);
    float dx = std::max(ax - kHalf, 0.0f), dz = std::max(az - kHalf, 0.0f);
    float d = std::sqrt(dx * dx + dz * dz);              // city ke kinare se doori
    if (d <= 0.0f) return 0.0f;                          // city ke andar samtal

    float ramp = smoothstep(0.0f, 40.0f, d);             // kinare se dheere dheere dhalaan shuru
    float e = std::max(ax, az);
    float edge = 1.0f - smoothstep(235.0f, 295.0f, e);   // sabse bahar wapas neeche (ret)
    float hills = (std::sin(x * 0.035f + 1.3f) * std::cos(z * 0.028f + 0.7f)
                 + 0.5f * std::sin((x + z) * 0.07f)) * 2.0f;     // halki unchai-nichai
    float h = (0.04f * d + hills * 0.8f) * ramp * edge;
    return h > 0.0f ? h : 0.0f;
}

// Zameen + sadak ka samtal hissa + pad. Sadak ki "lift" (0.15) ke bina: terrain mesh isi se banta hai.
float World::heightRaw(float x, float z) const {
    float h = terrainBase(x, z);

    // Sadkein: chaudai tak samtal (lambai me dhalaan), kinare par dheere dheere zameen se mil jati hain
    for (const Road& r : roads_) {
        float t = r.alongX ? x : z;
        float l = (r.alongX ? z : x) - r.c;
        float tc = std::max(r.t0, std::min(r.t1, t));
        float dt = t - tc;
        float dist = std::sqrt(dt * dt + l * l);
        float w = 1.0f - smoothstep(r.halfW + 3.0f, r.halfW + 13.0f, dist);
        if (w > 0.0f) {
            float prof = r.alongX ? terrainBase(tc, r.c) : terrainBase(r.c, tc);
            h = h * (1.0f - w) + prof * w;
        }
    }

    // Pads
    for (const Pad& p : pads_) {
        float dx = x - p.x, dz = z - p.z;
        float dist = std::sqrt(dx * dx + dz * dz);
        float w = 1.0f - smoothstep(p.r0, p.r1, dist);   // 1 = bilkul samtal, 0 = apni dhalaan
        if (w > 0.0f) h = h * (1.0f - w) + p.h * w;
    }
    return h;
}

// Zameen ki jaali ki unchai: sadak ke neeche halka gaddha (city ke paas khatam, wahan barabar)
float World::heightMesh(float x, float z) const {
    float sink = 0.0f;
    for (const Road& r : roads_) {
        float t = r.alongX ? x : z;
        float l = (r.alongX ? z : x) - r.c;
        float tc = std::max(r.t0, std::min(r.t1, t));
        float dt = t - tc;
        float dist = std::sqrt(dt * dt + l * l);
        float tp = smoothstep(0.0f, 10.0f, std::fabs(t - r.joinT));
        float s = 0.5f * tp * (1.0f - smoothstep(r.halfW + 2.0f, r.halfW + 14.0f, dist));
        sink = std::max(sink, s);
    }
    return heightRaw(x, z) - sink;
}

// Chalne ki asli unchai (gaadi/player/camera isi se chalte hain): sadak par 0.15 upar, city ke paas 0
float World::groundHeight(float x, float z) const {
    float h = heightRaw(x, z);
    float lift = 0.0f;
    for (const Road& r : roads_) {
        float t = r.alongX ? x : z;
        float l = (r.alongX ? z : x) - r.c;
        float tc = std::max(r.t0, std::min(r.t1, t));
        float dt = t - tc;
        float dist = std::sqrt(dt * dt + l * l);
        float tp = smoothstep(0.0f, 10.0f, std::fabs(t - r.joinT));
        float w = tp * (1.0f - smoothstep(r.halfW - 0.4f, r.halfW, dist));
        lift = std::max(lift, w);
    }
    return h + 0.15f * lift;
}

void World::addPad(float x, float z, float flatR, float blendR) {
    Pad p;
    p.x = x;
    p.z = z;
    p.r0 = flatR;
    p.r1 = blendR;
    p.h = terrainBase(x, z);                             // beech ki asli unchai par samtal
    pads_.push_back(p);
}

bool World::insidePad(float x, float z, float margin) const {
    for (const Pad& p : pads_) {
        float dx = x - p.x, dz = z - p.z;
        if (std::sqrt(dx * dx + dz * dz) < p.r1 + margin) return true;
    }
    for (const Road& r : roads_) {
        float t = r.alongX ? x : z;
        float l = (r.alongX ? z : x) - r.c;
        float tc = std::max(r.t0, std::min(r.t1, t));
        float dt = t - tc;
        if (std::sqrt(dt * dt + l * l) < r.halfW + 6.0f + margin) return true;
    }
    return false;
}

void World::addRoad(bool alongX, float c, float t0, float t1, float joinT) {
    Road r;
    r.alongX = alongX;
    r.c = c;
    r.t0 = std::min(t0, t1);
    r.t1 = std::max(t0, t1);
    r.halfW = kRoad * 0.5f;
    r.joinT = joinT;
    roads_.push_back(r);
}

// Bahar ki sadkon ka mesh. Tukde zameen ki jaali (12.5 m) ke barabar, taaki ghaas sadak ke upar na aaye.
void World::buildRoads() {
    const float G = 12.5f;                 // buildLand ke chaukor ka size (q = 75 / 6)

    for (const Road& r : roads_) {
        MeshBuilder b;
        const float hw = r.halfW;
        const float len = r.t1 - r.t0;

        auto P = [&](float t, float l, float lift) {
            float x = r.alongX ? t : r.c + l;
            float z = r.alongX ? r.c + l : t;
            float tp = smoothstep(0.0f, 10.0f, std::fabs(t - r.joinT));   // city ke paas sadak zameen ke barabar
            return Vec3(x, heightRaw(x, z) + lift * tp, z);
        };
        auto lerpV = [](Vec3 a, Vec3 c, float f) { return a + (c - a) * f; };
        auto emit = [&](Vec3 a0, Vec3 a1, Vec3 b1, Vec3 b0, Vec3 col) {
            if (r.alongX) b.addQuad(a1, b1, b0, a0, col);
            else          b.addQuad(b0, b1, a1, a0, col);
        };

        // Tukdon ke kinare: t0, phir 12.5 ke multiples, phir t1
        std::vector<float> ts;
        ts.push_back(r.t0);
        for (float t = std::ceil((r.t0 + 0.01f) / G) * G; t < r.t1 - 0.01f; t += G) ts.push_back(t);
        ts.push_back(r.t1);

        for (size_t s = 0; s + 1 < ts.size(); s++) {
            float ta = ts[s], tb = ts[s + 1];
            Vec3 a0 = P(ta, -hw, 0.15f), a1 = P(ta, hw, 0.15f);
            Vec3 b1 = P(tb, hw, 0.15f), b0 = P(tb, -hw, 0.15f);
            emit(a0, a1, b1, b0, kAsphalt);
            
            // Sadak ke dono kinaron ki deewar (neeche tak), taaki neeche ka rang na dikhe
            const Vec3 skirt(0.14f, 0.14f, 0.17f);
            for (int sd = -1; sd <= 1; sd += 2) {
                float l = sd * hw;
                Vec3 ua = P(ta, l, 0.15f), ub = P(tb, l, 0.15f);
                Vec3 da = ua - Vec3(0.0f, 0.9f, 0.0f), db = ub - Vec3(0.0f, 0.9f, 0.0f);
                b.addQuad(ua, ub, db, da, skirt);
                b.addQuad(da, db, ub, ua, skirt);          // dono taraf se dikhe
            }
                        
            // Beech ki peeli lakeer: har tukde ke beech me, sadak ke upar 7 cm
            if (tb - ta > 8.0f && ta > r.t0 + 4.0f && tb < r.t1 - 4.0f) {
                Vec3 c0 = P(ta, -0.125f, 0.22f), c1 = P(ta, 0.125f, 0.22f);
                Vec3 d1 = P(tb, 0.125f, 0.22f), d0 = P(tb, -0.125f, 0.22f);
                emit(lerpV(c0, d0, 0.25f), lerpV(c1, d1, 0.25f),
                     lerpV(c1, d1, 0.75f), lerpV(c0, d0, 0.75f), kDash);
            }
        }

        Chunk c;
        c.mesh.set(b);
        float mid = (r.t0 + r.t1) * 0.5f;
        c.center = r.alongX ? Vec3(mid, 6.0f, r.c) : Vec3(r.c, 6.0f, mid);
        c.radius = len * 0.5f + 15.0f;
        if (r.alongX) {
            c.bmin = Vec3(r.t0, -2.0f, r.c - r.halfW - 1.0f);
            c.bmax = Vec3(r.t1, 14.0f, r.c + r.halfW + 1.0f);
        } else {
            c.bmin = Vec3(r.c - r.halfW - 1.0f, -2.0f, r.t0);
            c.bmax = Vec3(r.c + r.halfW + 1.0f, 14.0f, r.t1);
        }
        c.hasBox = true;
        chunks_.push_back(std::move(c));
    }
}

// City ke bahar ki jagahein (samtal pad par): Gun Store 2 aur Player ka ghar.
void World::buildSites() {
    {
        Vec3 p = gunStore2Pos();
        float gy = heightRaw(p.x, p.z);                // pad ki samtal unchai
        MeshBuilder b, ind;
        buildGunStore2(b, ind, col_, p.x, p.z, gy, places_, staff_);
        Chunk c;
        c.mesh.set(b);
        c.indoor.set(ind);
        c.hasIndoor = true;
        c.center = Vec3(p.x, gy + 5.0f, p.z);
        c.radius = 40.0f;
        c.bmin = Vec3(p.x - 20.0f, gy - 2.0f, p.z - 18.0f);
        c.bmax = Vec3(p.x + 20.0f, gy + 12.0f, p.z + 18.0f);
        c.hasBox = true;
        chunks_.push_back(std::move(c));
    }
    {
        Vec3 p = homePos();
        float gy = heightRaw(p.x, p.z);
        MeshBuilder b, ind;
        buildPlayerHome(b, ind, col_, p.x, p.z, gy, places_);
        Chunk c;
        c.mesh.set(b);
        c.indoor.set(ind);
        c.hasIndoor = true;
        c.center = Vec3(p.x + 10.0f, gy + 5.0f, p.z);
        c.radius = 40.0f;
        c.bmin = Vec3(p.x - 16.0f, gy - 2.0f, p.z - 15.0f);
        c.bmax = Vec3(p.x + 20.0f, gy + 9.0f, p.z + 15.0f);
        c.hasBox = true;
        chunks_.push_back(std::move(c));
    }
}

bool World::indoorAt(Vec3 p) const {
    // Health & Supply (block -72, -72)
    float cx = blockCenter(1), cz = blockCenter(1);
    if (p.x > cx - 13.6f && p.x < cx + 5.6f && p.z > cz - 13.6f && p.z < cz - 2.4f) return true;
    // Gun Store 1 (block 120, 72): dukaan aur range (180 degree ghumi hui)
    cx = blockCenter(5);
    cz = blockCenter(4);
    if (p.x > cx - 14.1f && p.x < cx + 12.6f && p.z > cz + 2.4f && p.z < cz + 13.6f) return true;
    // Gun Store 2
    Vec3 g = gunStore2Pos();
    if (p.x > g.x - 16.6f && p.x < g.x - 6.5f && p.z > g.z - 10.0f && p.z < g.z + 10.0f) return true;
    // Player ka ghar
    Vec3 h = homePos();
    if (p.x > h.x + 6.4f && p.x < h.x + 17.6f && p.z > h.z - 9.6f && p.z < h.z + 1.6f) return true;
    return false;
}


