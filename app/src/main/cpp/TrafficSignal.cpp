#include "TrafficSignal.h"
#include "ViewFrustum.h"
#include <cmath>

static const int N = World::kBlocks;

static float lc(int k) { return (k - World::kBlocks * 0.5f) * World::kPitch; }

// Ek poora chakkar 26 second: Z hara 10, peela 2, sab laal 1, X hara 10, peela 2, sab laal 1
void TrafficSignals::phase(int ix, int iz, int& zs, int& xs) const {
    const float T = 26.0f;
    float off = (float)((ix * 3 + iz * 5) % 7) * 3.7f;      // har chaurahe ka alag shuruaat
    float t = std::fmod(time_ + off, T);
    if (t < 10.0f)      { zs = 0; xs = 2; }
    else if (t < 12.0f) { zs = 1; xs = 2; }
    else if (t < 13.0f) { zs = 2; xs = 2; }
    else if (t < 23.0f) { zs = 2; xs = 0; }
    else if (t < 25.0f) { zs = 2; xs = 1; }
    else                { zs = 2; xs = 2; }
}

int TrafficSignals::state(int ix, int iz, int axis) const {
    int zs, xs;
    phase(ix, iz, zs, xs);
    return axis == 0 ? zs : xs;
}

// Arm a = aati gaadi ki disha: 0 = +Z chalti, 1 = +X chalti, 2 = -Z chalti, 3 = -X chalti
// (sx, sz) = seedha khambe ka kona; (ox, oz) = batti ka rukh (aati gaadi ki taraf)
// (lx0, lz0, lx1, lz1) = stop-line
struct ArmDef {
    float sx, sz, ox, oz;
    int axis;
    float lx0, lz0, lx1, lz1;
};

static const ArmDef kArms[4] = {
    { -1.0f, -1.0f,  0.0f, -1.0f, 0,  -6.0f, -6.9f,  0.0f, -6.3f },   // +Z chalti (lane x = -3)
    { -1.0f,  1.0f, -1.0f,  0.0f, 1,  -6.9f,  0.0f, -6.3f,  6.0f },   // +X chalti (lane z = +3)
    {  1.0f,  1.0f,  0.0f,  1.0f, 0,   0.0f,  6.3f,  6.0f,  6.9f },   // -Z chalti (lane x = +3)
    {  1.0f, -1.0f,  1.0f,  0.0f, 1,   6.3f, -6.0f,  6.9f,  0.0f },   // -X chalti (lane z = -3)
};

// (ix, iz) chaurahe ke kone (sx, sz) par koi block (footpath) hai?
static bool blockAt(int ix, int iz, float sx, float sz) {
    int bi = (sx < 0.0f) ? ix - 1 : ix;
    int bj = (sz < 0.0f) ? iz - 1 : iz;
    return bi >= 0 && bi < N && bj >= 0 && bj < N;
}

void TrafficSignals::init() {
    const Vec3 metal(0.18f, 0.19f, 0.22f);
    const Vec3 housing(0.10f, 0.10f, 0.12f);
    const Vec3 white(0.92f, 0.92f, 0.92f);
    const float P = 7.4f;        // chaurahe ke beech se khambe ki doori (footpath ka kona)

    const Vec3 bright[3] = { Vec3(0.15f, 1.00f, 0.35f), Vec3(1.00f, 0.85f, 0.15f), Vec3(1.00f, 0.15f, 0.10f) };
    const Vec3 dark[3]   = { Vec3(0.01f, 0.09f, 0.03f), Vec3(0.10f, 0.08f, 0.01f), Vec3(0.10f, 0.02f, 0.02f) };
    // state 0 hara, 1 peela, 2 laal. Upar se neeche: laal, peela, hara.
    const int lampState[3] = { 2, 1, 0 };
    const float lampY[3] = { 0.42f, 0.0f, -0.42f };

    for (int a = 0; a < 4; a++) {
        const ArmDef& d = kArms[a];
        for (int m = 0; m < 2; m++) {
            float sx = d.sx, sz = d.sz;
            if (m == 1) { if (d.axis == 0) sx = -sx; else sz = -sz; }    // ulta kona

            Vec3 base(sx * P, 0.0f, sz * P);
            Vec3 o(d.ox, 0.0f, d.oz);
            Vec3 hc = base + Vec3(0, 4.5f, 0) + o * 0.32f;

            // Khamba + stop-line
            MeshBuilder pm;
            pm.addBox(base + Vec3(0, 0.15f, 0), Vec3(0.45f, 0.3f, 0.45f), metal);
            pm.addBox(base + Vec3(0, 2.6f, 0), Vec3(0.18f, 5.2f, 0.18f), metal);
            pm.addBox(hc, Vec3(0.45f, 1.25f, 0.45f), housing);
            pm.addQuad(Vec3(d.lx0, 0.06f, d.lz1), Vec3(d.lx1, 0.06f, d.lz1),
                       Vec3(d.lx1, 0.06f, d.lz0), Vec3(d.lx0, 0.06f, d.lz0), white);
            pole_[a][m].set(pm);

            // Teen battiyan, teen halat ke liye
            Vec3 size = (d.oz != 0.0f) ? Vec3(0.28f, 0.28f, 0.06f) : Vec3(0.06f, 0.28f, 0.28f);
            for (int s = 0; s < 3; s++) {
                MeshBuilder lm;
                for (int i = 0; i < 3; i++) {
                    Vec3 center = hc + o * (0.225f + 0.03f) + Vec3(0, lampY[i], 0);
                    Vec3 col = (lampState[i] == s) ? bright[lampState[i]] : dark[lampState[i]];
                    lm.addBox(center, size, col);
                }
                lamp_[a][m][s].set(lm);
            }
        }
    }

    // Har chaurahe: kaun si taraf sadak hai, aur khamba kahan lage
    for (int ix = 0; ix <= N; ix++) {
        for (int iz = 0; iz <= N; iz++) {
            bool exists[4] = { iz > 0, ix > 0, iz < N, ix < N };
            Inter& I = inter_[ix][iz];
            for (int a = 0; a < 4; a++) {
                I.arm[a] = exists[a];
                I.mir[a] = -1;
                if (!exists[a]) continue;

                const ArmDef& d = kArms[a];
                float sx = d.sx, sz = d.sz;
                if (blockAt(ix, iz, sx, sz)) {
                    I.mir[a] = 0;
                } else {
                    if (d.axis == 0) sx = -sx; else sz = -sz;
                    if (blockAt(ix, iz, sx, sz)) I.mir[a] = 1;
                }
            }
        }
    }
}

void TrafficSignals::draw(ShaderLib& sh, const Mat4& vp, Vec3 camPos, int gen,
                          Vec3 restoreAmbient, Vec3 restoreSun, float restoreLightCount) {
    ViewFrustum fr;
    fr.set(vp);

    // Dikhne wale chaurahe chuno
    int vis[64][2];
    int nv = 0;
    for (int ix = 0; ix <= N; ix++) {
        for (int iz = 0; iz <= N; iz++) {
            Vec3 c(lc(ix), 3.0f, lc(iz));
            if (nv < 64 && fr.visible(c, 12.0f, camPos, 100.0f) &&
                !(occluded && occluded(Vec3(lc(ix) - 8.5f, 0.0f, lc(iz) - 8.5f),
                                       Vec3(lc(ix) + 8.5f, 6.0f, lc(iz) + 8.5f)))) {
                vis[nv][0] = ix;
                vis[nv][1] = iz;
                nv++;
            }
        }
    }
    if (nv == 0) return;

    Shader& s = sh.world;
    s.use();

    // 1) Khambe + stop-line (normal roshni). Sirf wahi taraf jahan sadak hai.
    for (int k = 0; k < nv; k++) {
        int ix = vis[k][0], iz = vis[k][1];
        Mat4 m = Mat4::translate(Vec3(lc(ix), 0.0f, lc(iz)));
        s.setMat4("uMVP", vp * m);
        s.setMat4("uModel", m);
        const Inter& I = inter_[ix][iz];
        for (int a = 0; a < 4; a++) {
            if (I.arm[a] && I.mir[a] >= 0) pole_[a][I.mir[a]].draw(gen);
        }
    }

    // 2) Battiyan: apna rang (suraj ki roshni se nahi)
    s.setVec3("uAmbient", Vec3(1.0f, 1.0f, 1.0f));
    s.setVec3("uSunColor", Vec3(0.0f, 0.0f, 0.0f));
    s.setFloat("uLCount", 0.0f);
    for (int k = 0; k < nv; k++) {
        int ix = vis[k][0], iz = vis[k][1];
        int zs, xs;
        phase(ix, iz, zs, xs);
        Mat4 m = Mat4::translate(Vec3(lc(ix), 0.0f, lc(iz)));
        s.setMat4("uMVP", vp * m);
        s.setMat4("uModel", m);
        const Inter& I = inter_[ix][iz];
        for (int a = 0; a < 4; a++) {
            if (!I.arm[a] || I.mir[a] < 0) continue;
            int st = (kArms[a].axis == 0) ? zs : xs;
            lamp_[a][I.mir[a]][st].draw(gen);
        }
    }
    s.setVec3("uAmbient", restoreAmbient);
    s.setVec3("uSunColor", restoreSun);
    s.setFloat("uLCount", restoreLightCount);
}