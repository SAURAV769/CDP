#include "Places.h"
#include <cstdint>
#include <cstring>
#include <cmath>

extern const uint8_t kFont[95][5];      // UI.cpp ka 5x7 font

// Useful constants
static const float TAU = 6.2831853f;

// ---------------------------------------------------------------------------
// Round wheel — tyre + hub + spokes (same style as Vehicle.cpp addWheel)
// ---------------------------------------------------------------------------

static void addWheel(MeshBuilder& w, float cx, float cy, float cz, float r,
                     Vec3 tireColor, Vec3 hubColor, Vec3 spokeColor) {
    const int N = 14;
    const float hw = r * 0.4f, hubR = r * 0.54f;
    const Vec3 tyre = tireColor;
    const Vec3 hub = hubColor;
    const Vec3 spoke = spokeColor;

    auto P = [&](float lx, float ly, float lz) { return Vec3(cx + lx, cy + ly, cz + lz); };

    for (int i = 0; i < N; i++) {
        float a0 = i * TAU / N, a1 = (i + 1) * TAU / N;
        float y0 = r * std::cos(a0), z0 = r * std::sin(a0);
        float y1 = r * std::cos(a1), z1 = r * std::sin(a1);

        // Tyre ka gola (bahar ki taraf)
        w.addQuad(P(-hw, y0, z0), P(-hw, y1, z1), P(hw, y1, z1), P(hw, y0, z0), tyre);

        // Dono taraf ki side
        w.addTri(P(hw, 0, 0), P(hw, y0, z0), P(hw, y1, z1), tyre);
        w.addTri(P(-hw, 0, 0), P(-hw, y1, z1), P(-hw, y0, z0), tyre);

        // Hub (beech ki chamakti gol plate)
        float hy0 = hubR * std::cos(a0), hz0 = hubR * std::sin(a0);
        float hy1 = hubR * std::cos(a1), hz1 = hubR * std::sin(a1);
        float hx = hw + 0.012f;
        w.addTri(P(hx, 0, 0), P(hx, hy0, hz0), P(hx, hy1, hz1), hub);
        w.addTri(P(-hx, 0, 0), P(-hx, hy1, hz1), P(-hx, hy0, hz0), hub);
    }

    // Teeliyan (cross) dono taraf
    for (int s = -1; s <= 1; s += 2) {
        float x = s * (hw + 0.026f);
        w.addBox(P(x, 0, 0), Vec3(0.02f, r * 1.77f, r * 0.17f), spoke);
        w.addBox(P(x, 0, 0), Vec3(0.02f, r * 0.17f, r * 1.77f), spoke);
    }
}

// ---------------------------------------------------------------------------
// 3D text board
// ---------------------------------------------------------------------------

void addSignText(MeshBuilder& b, const char* text, Vec3 center, float px, int facing,
                 Vec3 color, float depth) {
    static const float FX[4] = {0.0f, 1.0f, 0.0f, -1.0f};
    static const float FZ[4] = {1.0f, 0.0f, -1.0f, 0.0f};
    float fx = FX[facing], fz = FZ[facing];
    float rx = fz, rz = -fx;                     // padhne ki disha (deewar ke saamne khade vyakti ka daayan)

    int n = (int)std::strlen(text);
    float totalW = (n * 6 - 1) * px;

    for (int ci = 0; ci < n; ci++) {
        unsigned char ch = (unsigned char)text[ci];
        if (ch < 32 || ch > 126) ch = '?';
        const uint8_t* g = kFont[ch - 32];

        for (int col = 0; col < 5; col++) {
            uint8_t bits = g[col];
            int row = 0;
            while (row < 7) {
                if (bits & (1 << row)) {
                    int start = row;
                    while (row < 7 && (bits & (1 << row))) row++;
                    float u = (ci * 6 + col + 0.5f) * px - totalW * 0.5f;
                    float v = (3.5f - (start + (row - start) * 0.5f)) * px;
                    float hgt = (row - start) * px;
                    Vec3 c = center + Vec3(rx * u, v, rz * u) + Vec3(fx, 0.0f, fz) * (depth * 0.5f);
                    Vec3 size = (facing % 2 == 0) ? Vec3(px, hgt, depth) : Vec3(depth, hgt, px);
                    b.addBox(c, size, color);
                } else {
                    row++;
                }
            }
        }
    }
}

// ---------------------------------------------------------------------------
// Police Station
// ---------------------------------------------------------------------------

void buildPoliceStation(MeshBuilder& b, Collision& col, float cx, float cz,
                        std::vector<Place>& places) {
    const Vec3 navy(0.16f, 0.26f, 0.52f);
    const Vec3 white(0.90f, 0.92f, 0.96f);
    const Vec3 band(0.10f, 0.12f, 0.20f);
    const Vec3 roof(0.25f, 0.26f, 0.30f);
    const Vec3 glass(0.12f, 0.17f, 0.27f);
    const Vec3 asphalt(0.20f, 0.20f, 0.23f);
    const Vec3 lineC(0.92f, 0.92f, 0.92f);
    const Vec3 metal(0.55f, 0.57f, 0.60f);
    const Vec3 stone(0.70f, 0.70f, 0.74f);

    auto W = [&](float lx, float y, float lz) { return Vec3(cx + lx, y, cz + lz); };

    // ---- Imaarat: 26 x 14, do manzil (8.4 m). Aage ka muh z = +1 par ----
    b.addBox(W(0, 2.1f, -6), Vec3(26.0f, 4.2f, 14.0f), navy);
    b.addBox(W(0, 6.3f, -6), Vec3(26.0f, 4.2f, 14.0f), white);
    b.addBox(W(0, 4.2f, -6), Vec3(26.3f, 0.35f, 14.3f), band);
    b.addBox(W(0, 8.6f, -6), Vec3(26.6f, 0.4f, 14.6f), roof);
    col.addBox(W(0, 0, -6), 26.0f, 8.4f, 14.0f);

    // ---- Khidkiyan ----
    const float wy[2] = {2.4f, 6.6f};
    const float fxs[4] = {-10.5f, -7.5f, 7.5f, 10.5f};
    const float szs[3] = {-2.5f, -6.0f, -9.5f};
    const float bxs[4] = {-9.0f, -3.0f, 3.0f, 9.0f};
    for (int r = 0; r < 2; r++) {
        for (int k = 0; k < 4; k++) {
            b.addBox(W(fxs[k], wy[r], 1.03f), Vec3(2.0f, 1.7f, 0.06f), glass);      // saamne
            b.addBox(W(bxs[k], wy[r], -13.03f), Vec3(2.0f, 1.7f, 0.06f), glass);    // peeche
        }
        for (int k = 0; k < 3; k++) {
            b.addBox(W(-13.03f, wy[r], szs[k]), Vec3(0.06f, 1.7f, 2.0f), glass);    // baayein
            b.addBox(W(13.03f, wy[r], szs[k]), Vec3(0.06f, 1.7f, 2.0f), glass);     // daayein
        }
    }

    // ---- Darwaza, steps, chhajja ----
    b.addBox(W(0, 1.5f, 1.01f), Vec3(3.5f, 3.0f, 0.05f), band);                     // frame
    b.addBox(W(0, 1.4f, 1.04f), Vec3(3.0f, 2.8f, 0.08f), glass);                    // darwaza
    b.addBox(W(0, 0.12f, 1.9f), Vec3(5.0f, 0.24f, 1.8f), stone);                    // steps
    b.addBox(W(0, 3.5f, 2.6f), Vec3(8.0f, 0.3f, 3.4f), band);                       // chhajja
    for (int s = -1; s <= 1; s += 2) {
        b.addBox(W(3.6f * s, 1.75f, 4.0f), Vec3(0.3f, 3.5f, 0.3f), metal);          // khambe
        col.addBox(W(3.6f * s, 0, 4.0f), 0.4f, 3.5f, 0.4f);
    }

    // ---- Board: "POLICE" ----
    addSignText(b, "POLICE", W(0, 6.5f, 1.02f), 0.28f, 0, Vec3(0.08f, 0.14f, 0.35f));

    // ---- Chhat: antenna, AC, laal-neeli batti ----
    b.addBox(W(9, 11.3f, -10), Vec3(0.15f, 5.0f, 0.15f), roof);
    b.addBox(W(-8, 9.4f, -8), Vec3(3.0f, 1.2f, 2.0f), metal);
    b.addBox(W(-3, 9.2f, -9), Vec3(2.0f, 0.8f, 1.6f), metal);
    b.addBox(W(-12, 9.05f, 0.2f), Vec3(0.9f, 0.5f, 0.9f), Vec3(0.95f, 0.10f, 0.10f));
    b.addBox(W(12, 9.05f, 0.2f), Vec3(0.9f, 0.5f, 0.9f), Vec3(0.10f, 0.25f, 0.95f));

    // ---- Saamne parking: asphalt + lakeeren ----
    b.addQuad(W(-14, 0.04f, 15), W(14, 0.04f, 15), W(14, 0.04f, 3), W(-14, 0.04f, 3), asphalt);
    const float lines[4] = {-10.0f, -6.0f, 6.0f, 10.0f};
    for (float lx : lines)
        b.addQuad(W(lx - 0.06f, 0.06f, 12), W(lx + 0.06f, 0.06f, 12),
                  W(lx + 0.06f, 0.06f, 7), W(lx - 0.06f, 0.06f, 7), lineC);

    // ---- Do khadi police gaadiyan (naak sadak ki taraf) ----
    auto policeCar = [&](float x, float z) {
        b.addBox(W(x, 0.55f, z), Vec3(1.8f, 0.55f, 4.2f), white);
        b.addBox(W(x, 0.35f, z), Vec3(1.84f, 0.20f, 4.0f), navy);
        b.addBox(W(x, 1.07f, z - 0.25f), Vec3(1.5f, 0.50f, 2.1f), glass);
        b.addBox(W(x, 1.36f, z - 0.25f), Vec3(1.55f, 0.08f, 2.0f), white);
        b.addBox(W(x - 0.3f, 1.5f, z - 0.25f), Vec3(0.5f, 0.12f, 0.3f), Vec3(0.95f, 0.10f, 0.10f));
        b.addBox(W(x + 0.3f, 1.5f, z - 0.25f), Vec3(0.5f, 0.12f, 0.3f), Vec3(0.10f, 0.25f, 0.95f));
        // Round tyres for police cars (same style as in Vehicle.cpp)
        // Lowered y=0.1f to avoid z-fighting with car body (body y 0.275-0.825)
        for (int sx = -1; sx <= 1; sx += 2)
            for (int sz = -1; sz <= 1; sz += 2)
                addWheel(b, x + 0.95f * sx, 0.1f, z + 1.3f * sz, 0.35f,
                          Vec3(0.08f, 0.08f, 0.09f),   // tyre
                          Vec3(0.70f, 0.70f, 0.75f),   // hub
                          Vec3(0.88f, 0.88f, 0.92f));  // spoke
    col.addBox(W(x, 0, z), 1.9f, 1.5f, 4.3f);
};
policeCar(-8.0f, 10.0f);
policeCar(8.0f, 10.0f);

    // ---- Jhanda ----
    b.addBox(W(12, 3.5f, 13), Vec3(0.12f, 7.0f, 0.12f), metal);
    b.addBox(W(12.9f, 6.2f, 13), Vec3(1.6f, 1.0f, 0.05f), Vec3(0.12f, 0.22f, 0.65f));
    col.addBox(W(12, 0, 13), 0.3f, 7.0f, 0.3f);

    places.push_back({"POLICE STATION", W(0, 0, 3.0f), 4.0f});
}

// ---------------------------------------------------------------------------
// Hospital
// ---------------------------------------------------------------------------

static void addAmbulance(MeshBuilder& b, Collision& col, Vec3 p) {
    const Vec3 white(0.95f, 0.95f, 0.97f);
    const Vec3 red(0.85f, 0.10f, 0.12f);
    const Vec3 glass(0.12f, 0.17f, 0.27f);
    const Vec3 wheel(0.08f, 0.08f, 0.09f);

    b.addBox(p + Vec3(0.0f, 1.15f, -0.8f), Vec3(2.0f, 1.7f, 3.0f), white);         // peeche ka dabba
    b.addBox(p + Vec3(0.0f, 0.90f, 1.7f), Vec3(2.0f, 1.2f, 1.7f), white);          // cabin
    b.addBox(p + Vec3(0.0f, 1.05f, 2.57f), Vec3(1.8f, 0.5f, 0.08f), glass);        // sheesha
    b.addBox(p + Vec3(0.0f, 0.75f, 0.2f), Vec3(2.04f, 0.25f, 4.4f), red);          // laal patti
    for (int s = -1; s <= 1; s += 2) {
        b.addBox(p + Vec3(1.03f * s, 1.3f, -0.8f), Vec3(0.06f, 0.9f, 0.28f), red); // side ka cross
        b.addBox(p + Vec3(1.03f * s, 1.3f, -0.8f), Vec3(0.06f, 0.28f, 0.9f), red);
    }
    b.addBox(p + Vec3(-0.35f, 1.62f, 1.7f), Vec3(0.55f, 0.15f, 0.3f), Vec3(0.95f, 0.10f, 0.10f));
    b.addBox(p + Vec3(0.35f, 1.62f, 1.7f), Vec3(0.55f, 0.15f, 0.3f), Vec3(0.10f, 0.25f, 0.95f));
    for (int sx = -1; sx <= 1; sx += 2)
        for (int sz = -1; sz <= 1; sz += 2)
            b.addBox(p + Vec3(1.0f * sx, 0.35f, 1.5f * sz), Vec3(0.28f, 0.70f, 0.70f), wheel);
    col.addBox(Vec3(p.x, 0.0f, p.z), 2.1f, 2.0f, 4.9f);
}

void buildHospital(MeshBuilder& b, Collision& col, float cx, float cz,
                   std::vector<Place>& places) {
    const Vec3 white(0.94f, 0.95f, 0.97f);
    const Vec3 teal(0.20f, 0.62f, 0.68f);
    const Vec3 red(0.85f, 0.10f, 0.12f);
    const Vec3 roof(0.25f, 0.26f, 0.30f);
    const Vec3 glass(0.12f, 0.17f, 0.27f);
    const Vec3 asphalt(0.20f, 0.20f, 0.23f);
    const Vec3 metal(0.55f, 0.57f, 0.60f);
    const Vec3 green(0.20f, 0.50f, 0.25f);
    const Vec3 yellow(0.95f, 0.85f, 0.20f);
    const Vec3 stone(0.70f, 0.70f, 0.74f);

    // Ye imaarat 180 degree ghumi hui banti hai: local +Z (darwaza) = world -Z (uttar)
    auto W = [&](float lx, float y, float lz) { return Vec3(cx - lx, y, cz - lz); };

    // ---- Imaarat: 28 x 14, teen manzil (11.4 m). Aage ka muh lz = +1 par ----
    b.addBox(W(0, 5.7f, -6), Vec3(28.0f, 11.4f, 14.0f), white);
    b.addBox(W(0, 3.8f, -6), Vec3(28.3f, 0.3f, 14.3f), teal);
    b.addBox(W(0, 7.6f, -6), Vec3(28.3f, 0.3f, 14.3f), teal);
    b.addBox(W(0, 11.6f, -6), Vec3(28.6f, 0.4f, 14.6f), roof);
    col.addBox(W(0, 0, -6), 28.0f, 11.4f, 14.0f);

    // ---- Khidkiyan ----
    const float wy[3] = {2.1f, 5.9f, 9.7f};
    const float fxLow[6] = {-10.6f, -7.6f, -4.6f, 4.6f, 7.6f, 10.6f};
    const float fxTop[4] = {-12.6f, -10.2f, 10.2f, 12.6f};         // beech me board hai
    const float szs[3] = {-3.0f, -6.5f, -10.0f};
    for (int r = 0; r < 3; r++) {
        if (r < 2) {
            for (int k = 0; k < 6; k++)
                b.addBox(W(fxLow[k], wy[r], 1.03f), Vec3(1.8f, 1.6f, 0.06f), glass);
        } else {
            for (int k = 0; k < 4; k++)
                b.addBox(W(fxTop[k], wy[r], 1.03f), Vec3(1.8f, 1.6f, 0.06f), glass);
        }
        for (int k = 0; k < 7; k++)
            b.addBox(W(-10.5f + 3.5f * k, wy[r], -13.03f), Vec3(1.8f, 1.6f, 0.06f), glass);   // peeche
        for (int k = 0; k < 3; k++) {
            b.addBox(W(-14.03f, wy[r], szs[k]), Vec3(0.06f, 1.6f, 1.8f), glass);               // dono side
            b.addBox(W(14.03f, wy[r], szs[k]), Vec3(0.06f, 1.6f, 1.8f), glass);
        }
    }

    // ---- Darwaza, steps, chhajja (ambulance bay) ----
    b.addBox(W(0, 1.6f, 1.01f), Vec3(4.5f, 3.2f, 0.05f), teal);                    // frame
    b.addBox(W(0, 1.5f, 1.04f), Vec3(4.0f, 3.0f, 0.08f), glass);                   // double darwaza
    b.addBox(W(0, 1.5f, 1.05f), Vec3(0.12f, 3.0f, 0.1f), teal);                    // beech ki patti
    b.addBox(W(0, 0.12f, 2.0f), Vec3(6.0f, 0.24f, 2.0f), stone);                   // steps
    b.addBox(W(0, 3.9f, 4.2f), Vec3(12.0f, 0.35f, 4.4f), teal);                    // chhajja
    for (int s = -1; s <= 1; s += 2) {
        b.addBox(W(5.5f * s, 1.95f, 6.0f), Vec3(0.3f, 3.9f, 0.3f), metal);
        col.addBox(W(5.5f * s, 0, 6.0f), 0.4f, 3.9f, 0.4f);
    }

    // ---- Facade par laal cross + board "HOSPITAL" ----
    b.addBox(W(0, 5.7f, 1.04f), Vec3(0.7f, 2.2f, 0.08f), red);
    b.addBox(W(0, 5.7f, 1.04f), Vec3(2.2f, 0.7f, 0.08f), red);
    addSignText(b, "HOSPITAL", W(0, 9.6f, 1.02f), 0.30f, 2, red);

    // ---- Chhat: helipad (peela H), cross, AC ----
    b.addBox(W(7, 11.9f, -6), Vec3(9.0f, 0.2f, 9.0f), Vec3(0.20f, 0.21f, 0.24f));
    b.addBox(W(5.4f, 12.03f, -6), Vec3(0.7f, 0.05f, 4.5f), yellow);
    b.addBox(W(8.6f, 12.03f, -6), Vec3(0.7f, 0.05f, 4.5f), yellow);
    b.addBox(W(7.0f, 12.03f, -6), Vec3(3.4f, 0.05f, 0.7f), yellow);
    b.addBox(W(-9, 14.0f, -6), Vec3(1.0f, 4.0f, 0.5f), red);                       // khada cross
    b.addBox(W(-9, 14.8f, -6), Vec3(3.2f, 1.0f, 0.5f), red);
    b.addBox(W(-4, 12.4f, -9), Vec3(3.0f, 1.2f, 2.0f), metal);
    b.addBox(W(-12, 12.2f, -3), Vec3(2.0f, 0.8f, 1.6f), metal);

    // ---- Saamne ambulance bay: asphalt ----
    b.addQuad(W(-10, 0.04f, 15), W(10, 0.04f, 15), W(10, 0.04f, 3), W(-10, 0.04f, 3), asphalt);
    b.addQuad(W(-0.15f, 0.06f, 15), W(0.15f, 0.06f, 15), W(0.15f, 0.06f, 7.5f), W(-0.15f, 0.06f, 7.5f), yellow);

    // ---- 2 khadi ambulance ----
    addAmbulance(b, col, W(-6.0f, 0, 9.5f) + Vec3(0, 0, 0));
    addAmbulance(b, col, W(6.0f, 0, 9.5f));

    // ---- Dono taraf hedge ----
    for (int s = -1; s <= 1; s += 2) {
        b.addBox(W(12.0f * s, 0.5f, 9.0f), Vec3(2.4f, 1.0f, 10.0f), green);
        col.addBox(W(12.0f * s, 0, 9.0f), 2.4f, 1.0f, 10.0f);
    }

    places.push_back({"HOSPITAL", W(0, 0, 3.0f), 4.0f});
}

// ---------------------------------------------------------------------------
// Car Store
// ---------------------------------------------------------------------------

// Ek bikri wali gaadi (naak +Z ki taraf). p = zameen par beech ka point (p.y = wahan ki unchai).
static void addCarModel(MeshBuilder& b, Collision& col, Vec3 p, Vec3 color, bool withCol) {
    const Vec3 glass(0.10f, 0.14f, 0.22f);
    const Vec3 head(1.0f, 0.95f, 0.70f);
    const Vec3 tail(0.90f, 0.10f, 0.10f);
    const Vec3 bumper(0.18f, 0.18f, 0.20f);
    const Vec3 wheel(0.08f, 0.08f, 0.09f);

    b.addBox(p + Vec3(0.0f, 0.55f, 0.0f), Vec3(1.8f, 0.55f, 4.2f), color);
    b.addBox(p + Vec3(0.0f, 1.07f, -0.25f), Vec3(1.5f, 0.50f, 2.1f), glass);
    b.addBox(p + Vec3(0.0f, 1.36f, -0.25f), Vec3(1.55f, 0.08f, 2.0f), color);
    b.addBox(p + Vec3(-0.6f, 0.65f, 2.11f), Vec3(0.42f, 0.20f, 0.05f), head);
    b.addBox(p + Vec3(0.6f, 0.65f, 2.11f), Vec3(0.42f, 0.20f, 0.05f), head);
    b.addBox(p + Vec3(-0.62f, 0.68f, -2.11f), Vec3(0.42f, 0.18f, 0.05f), tail);
    b.addBox(p + Vec3(0.62f, 0.68f, -2.11f), Vec3(0.42f, 0.18f, 0.05f), tail);
    b.addBox(p + Vec3(0.0f, 0.33f, 2.15f), Vec3(1.8f, 0.20f, 0.15f), bumper);
    b.addBox(p + Vec3(0.0f, 0.33f, -2.15f), Vec3(1.8f, 0.20f, 0.15f), bumper);
    for (int sx = -1; sx <= 1; sx += 2)
        for (int sz = -1; sz <= 1; sz += 2)
            b.addBox(p + Vec3(0.95f * sx, 0.35f, 1.3f * sz), Vec3(0.28f, 0.70f, 0.70f), wheel);
    if (withCol) col.addBox(Vec3(p.x, p.y, p.z), 1.9f, 1.5f, 4.3f);
}

void buildCarStore(MeshBuilder& b, Collision& col, float cx, float cz,
                   std::vector<Place>& places, std::vector<StaffSpec>& staff) {
    const Vec3 white(0.90f, 0.91f, 0.94f);
    const Vec3 wall(0.82f, 0.83f, 0.87f);
    const Vec3 dark(0.12f, 0.12f, 0.15f);
    const Vec3 orange(0.95f, 0.50f, 0.10f);
    const Vec3 roof(0.25f, 0.26f, 0.30f);
    const Vec3 glass(0.12f, 0.17f, 0.27f);
    const Vec3 floorC(0.22f, 0.22f, 0.26f);
    const Vec3 asphalt(0.20f, 0.20f, 0.23f);
    const Vec3 lineC(0.92f, 0.92f, 0.92f);
    const Vec3 metal(0.55f, 0.57f, 0.60f);

    auto W = [&](float lx, float y, float lz) { return Vec3(cx + lx, y, cz + lz); };

    // ---- Shoroom (khula saamne se): x -14 se 8, z -14 se -2 ----
    b.addQuad(W(-14, 0.03f, -2), W(8, 0.03f, -2), W(8, 0.03f, -14), W(-14, 0.03f, -14), floorC);

    b.addBox(W(-3, 2.65f, -14), Vec3(22.0f, 5.3f, 0.4f), wall);                  // peeche ki deewar
    b.addBox(W(-3, 3.5f, -13.78f), Vec3(21.6f, 0.4f, 0.05f), orange);            // andar ki narangi patti
    b.addBox(W(-14, 2.65f, -8), Vec3(0.4f, 5.3f, 12.0f), wall);                  // baayein ki deewar
    col.addBox(W(-3, 0, -14), 22.0f, 5.3f, 0.4f);
    col.addBox(W(-14, 0, -8), 0.4f, 5.3f, 12.0f);

    b.addBox(W(-3, 5.5f, -7.0f), Vec3(23.0f, 0.4f, 15.0f), roof);                // chhat
    b.addBox(W(-3, 4.5f, -2.0f), Vec3(22.4f, 1.6f, 0.5f), dark);                 // saamne ka beam
    const float colX[5] = {-14.0f, -8.5f, -3.0f, 2.5f, 8.0f};
    for (float x : colX) {
        b.addBox(W(x, 1.85f, -2.0f), Vec3(0.5f, 3.7f, 0.5f), white);             // khambe
        col.addBox(W(x, 0, -2.0f), 0.6f, 3.7f, 0.6f);
    }
    addSignText(b, "CAR STORE", W(-3, 4.5f, -1.76f), 0.20f, 0, orange);

    // ---- Podium par 3 display gaadiyan (andar) ----
    const Vec3 dispCol[3] = {Vec3(0.90f, 0.12f, 0.15f), Vec3(0.98f, 0.82f, 0.15f), Vec3(0.10f, 0.75f, 0.80f)};
    const float dispX[3] = {-9.0f, -3.0f, 3.0f};
    for (int i = 0; i < 3; i++) {
        b.addBox(W(dispX[i], 0.1f, -8.0f), Vec3(4.4f, 0.2f, 7.0f), white);       // podium
        addCarModel(b, col, W(dispX[i], 0.2f, -8.0f), dispCol[i], true);
    }

    // ---- Office block (daayein, 2 manzil) ----
    b.addBox(W(11.25f, 3.5f, -8), Vec3(6.5f, 7.0f, 12.0f), white);
    b.addBox(W(11.25f, 3.6f, -8), Vec3(6.7f, 0.4f, 12.2f), orange);
    b.addBox(W(11.25f, 7.2f, -8), Vec3(6.9f, 0.4f, 12.4f), roof);
    col.addBox(W(11.25f, 0, -8), 6.5f, 7.0f, 12.0f);
    b.addBox(W(11.25f, 1.3f, -1.97f), Vec3(1.6f, 2.6f, 0.06f), glass);           // darwaza
    b.addBox(W(9.3f, 2.0f, -1.97f), Vec3(1.8f, 1.6f, 0.06f), glass);
    b.addBox(W(13.2f, 2.0f, -1.97f), Vec3(1.8f, 1.6f, 0.06f), glass);
    b.addBox(W(9.6f, 5.4f, -1.97f), Vec3(1.8f, 1.6f, 0.06f), glass);
    b.addBox(W(12.9f, 5.4f, -1.97f), Vec3(1.8f, 1.6f, 0.06f), glass);
    for (int r = 0; r < 2; r++)
        for (int k = 0; k < 3; k++)
            b.addBox(W(14.53f, r == 0 ? 2.0f : 5.4f, -4.5f - 3.0f * k), Vec3(0.06f, 1.6f, 1.8f), glass);
    b.addBox(W(10, 7.7f, -9), Vec3(2.2f, 0.9f, 1.6f), metal);                    // chhat ka AC

    // ---- Saamne lot: asphalt + bikri ki 8 gaadiyan ----
    b.addQuad(W(-14, 0.04f, 15), W(14.5f, 0.04f, 15), W(14.5f, 0.04f, -2), W(-14, 0.04f, -2), asphalt);
    for (int row = 0; row < 2; row++) {
        for (int k = 0; k < 4; k++) {
            float x = -10.0f + 6.0f * k;
            float z = row == 0 ? 3.5f : 11.0f;
            // lakeeren
            b.addQuad(W(x - 3.0f - 0.06f, 0.06f, z + 2.6f), W(x - 3.0f + 0.06f, 0.06f, z + 2.6f),
                      W(x - 3.0f + 0.06f, 0.06f, z - 2.6f), W(x - 3.0f - 0.06f, 0.06f, z - 2.6f), lineC);
        }
    }
    const Vec3 saleCol[8] = {
        Vec3(0.92f, 0.92f, 0.95f), Vec3(0.55f, 0.35f, 0.90f), Vec3(0.95f, 0.45f, 0.70f), Vec3(0.25f, 0.65f, 0.35f),
        Vec3(0.95f, 0.55f, 0.15f), Vec3(0.20f, 0.35f, 0.80f), Vec3(0.75f, 0.75f, 0.78f), Vec3(0.85f, 0.15f, 0.20f)
    };
    int n = 0;
    for (int row = 0; row < 2; row++) {
        for (int k = 0; k < 4; k++) {
            float x = -10.0f + 6.0f * k;
            float z = row == 0 ? 3.5f : 11.0f;
            addCarModel(b, col, W(x, 0.0f, z), saleCol[n++], true);
        }
    }

    // ---- Pylon sign "CARS" ----
    b.addBox(W(12.5f, 4.5f, 13.5f), Vec3(0.5f, 9.0f, 0.5f), metal);
    b.addBox(W(12.5f, 9.4f, 13.5f), Vec3(8.0f, 2.6f, 0.4f), dark);
    addSignText(b, "CARS", W(12.5f, 9.4f, 13.71f), 0.28f, 0, orange);
    col.addBox(W(12.5f, 0, 13.5f), 0.7f, 9.0f, 0.7f);

    StaffSpec sm;                                  // salesman shoroom me
    sm.pos = W(-6.0f, 0.03f, -3.2f);
    sm.yaw = 0.0f;
    sm.variant = 3;
    sm.lookAtPlayer = true;
    staff.push_back(sm);

    places.push_back({"CAR STORE", W(-3, 0, 1.0f), 6.0f});
}

// ---------------------------------------------------------------------------
// Health & Supply Store
// ---------------------------------------------------------------------------

// Delivery van (naak +Z). p = zameen par beech ka point.
static void addDeliveryVan(MeshBuilder& b, Collision& col, Vec3 p) {
    const Vec3 white(0.94f, 0.95f, 0.96f);
    const Vec3 green(0.15f, 0.62f, 0.36f);
    const Vec3 glass(0.10f, 0.14f, 0.22f);
    const Vec3 wheel(0.08f, 0.08f, 0.09f);

    b.addBox(p + Vec3(0.0f, 1.7f, -0.7f), Vec3(2.3f, 2.4f, 4.4f), white);          // cargo dabba
    b.addBox(p + Vec3(0.0f, 1.0f, -0.7f), Vec3(2.34f, 0.35f, 4.4f), green);        // hari patti
    b.addBox(p + Vec3(0.0f, 1.2f, 2.1f), Vec3(2.2f, 1.6f, 1.8f), white);           // cabin
    b.addBox(p + Vec3(0.0f, 1.55f, 3.02f), Vec3(1.8f, 0.6f, 0.06f), glass);        // sheesha
    for (int s = -1; s <= 1; s += 2) {
        b.addBox(p + Vec3(1.16f * s, 1.9f, -0.7f), Vec3(0.04f, 0.9f, 0.3f), green);   // side ka cross
        b.addBox(p + Vec3(1.16f * s, 1.9f, -0.7f), Vec3(0.04f, 0.3f, 0.9f), green);
    }
    for (int sx = -1; sx <= 1; sx += 2) {
        b.addBox(p + Vec3(1.1f * sx, 0.4f, -1.8f), Vec3(0.30f, 0.80f, 0.80f), wheel);
        b.addBox(p + Vec3(1.1f * sx, 0.4f, 2.0f), Vec3(0.30f, 0.80f, 0.80f), wheel);
    }
    col.addBox(Vec3(p.x, p.y, p.z + 0.05f), 2.4f, 3.0f, 6.0f);
}

void buildHealthSupply(MeshBuilder& b, MeshBuilder& ind, Collision& col, float cx, float cz,
                       std::vector<Place>& places, std::vector<StaffSpec>& staff) {
    const Vec3 white(0.93f, 0.95f, 0.94f);
    const Vec3 green(0.15f, 0.62f, 0.36f);
    const Vec3 dkGreen(0.10f, 0.45f, 0.25f);
    const Vec3 whGray(0.60f, 0.66f, 0.62f);
    const Vec3 roof(0.25f, 0.26f, 0.30f);
    const Vec3 glass(0.12f, 0.17f, 0.27f);
    const Vec3 asphalt(0.20f, 0.20f, 0.23f);
    const Vec3 lineC(0.92f, 0.92f, 0.92f);
    const Vec3 metal(0.55f, 0.57f, 0.60f);
    const Vec3 crate(0.65f, 0.50f, 0.30f);

    // Andar ke rang
    const Vec3 floorC(0.84f, 0.86f, 0.85f);
    const Vec3 stripeC(0.15f, 0.62f, 0.36f);
    const Vec3 inWall(0.95f, 0.96f, 0.95f);
    const Vec3 ceilC(0.97f, 0.97f, 0.98f);
    const Vec3 sky(0.75f, 0.88f, 1.00f);
    const Vec3 shelfC(0.80f, 0.82f, 0.85f);
    const Vec3 counterC(0.90f, 0.92f, 0.90f);
    const Vec3 dark(0.08f, 0.08f, 0.10f);
    const Vec3 fridgeC(0.70f, 0.85f, 0.95f);
    const Vec3 lampC(1.40f, 1.35f, 1.20f);
    const Vec3 prod[5] = {
        Vec3(0.95f, 0.35f, 0.35f), Vec3(0.30f, 0.65f, 0.95f), Vec3(0.95f, 0.85f, 0.25f),
        Vec3(0.35f, 0.80f, 0.50f), Vec3(0.90f, 0.90f, 0.95f)
    };

    auto W = [&](float lx, float y, float lz) { return Vec3(cx + lx, y, cz + lz); };
    auto I = [&](float lx, float y, float lz, float sx, float sy, float sz, Vec3 c) {
        ind.addBox(W(lx, y, lz), Vec3(sx, sy, sz), c);
    };
    auto IP = [&](float lx, float lz, float sx, float sy, float sz, Vec3 c) {   // takkar wali cheez
        I(lx, 0.03f + sy * 0.5f, lz, sx, sy, sz, c);
        col.addBox(W(lx, 0.0f, lz), sx, sy, sz);
    };
    auto QD = [&](Vec3 a, Vec3 b2, Vec3 c2, Vec3 d, Vec3 col2) {                // dono taraf se dikhe
        ind.addQuad(a, b2, c2, d, col2);
        ind.addQuad(d, c2, b2, a, col2);
    };

    // ---- Dukaan: x -14 se 6, z -14 se -2, 5 m. Andar se khokhli, saamne darwaza (lx -5.3 se -2.7) ----
    b.addBox(W(-9.65f, 2.5f, -2.2f), Vec3(8.7f, 5.0f, 0.4f), white);          // saamne baayein
    b.addBox(W(1.65f, 2.5f, -2.2f), Vec3(8.7f, 5.0f, 0.4f), white);           // saamne daayein
    b.addBox(W(-4.0f, 3.8f, -2.2f), Vec3(2.6f, 2.4f, 0.4f), white);           // darwaze ke upar
    b.addBox(W(-4.0f, 2.5f, -13.8f), Vec3(20.0f, 5.0f, 0.4f), white);         // peeche
    b.addBox(W(-13.8f, 2.5f, -8.0f), Vec3(0.4f, 5.0f, 12.0f), white);         // baayein
    b.addBox(W(5.8f, 2.5f, -8.0f), Vec3(0.4f, 5.0f, 12.0f), white);           // daayein
    b.addBox(W(-4.0f, 4.85f, -8.0f), Vec3(20.0f, 0.3f, 12.0f), white);        // chhat
    b.addBox(W(-4.0f, 5.2f, -8.0f), Vec3(21.0f, 0.4f, 13.0f), roof);
    b.addBox(W(-9.65f, 0.2f, -1.97f), Vec3(8.9f, 0.4f, 0.1f), dkGreen);       // neeche ki hari patti
    b.addBox(W(1.65f, 0.2f, -1.97f), Vec3(8.9f, 0.4f, 0.1f), dkGreen);
    b.addBox(W(-4.0f, 0.2f, -14.03f), Vec3(20.2f, 0.4f, 0.1f), dkGreen);
    b.addBox(W(-14.03f, 0.2f, -8.0f), Vec3(0.1f, 0.4f, 12.2f), dkGreen);
    b.addBox(W(6.03f, 0.2f, -8.0f), Vec3(0.1f, 0.4f, 12.2f), dkGreen);

    col.addBox(W(-9.65f, 0, -2.2f), 8.7f, 5.0f, 0.4f);
    col.addBox(W(1.65f, 0, -2.2f), 8.7f, 5.0f, 0.4f);
    col.addBox(W(-4.0f, 0, -13.8f), 20.0f, 5.0f, 0.4f);
    col.addBox(W(-13.8f, 0, -8.0f), 0.4f, 5.0f, 12.0f);
    col.addBox(W(5.8f, 0, -8.0f), 0.4f, 5.0f, 12.0f);
    col.addBox(W(-4.0f, 4.7f, -8.0f), 20.0f, 0.3f, 12.0f);                    // chhat (sirf camera ko rokti hai)

    // saamne: shishe (bahar ki taraf), darwaze ka frame
    const float winX[4] = {-11.2f, -7.6f, 0.0f, 3.6f};
    for (float x : winX) b.addBox(W(x, 1.7f, -1.97f), Vec3(2.8f, 2.2f, 0.06f), glass);
    b.addBox(W(-5.35f, 1.3f, -2.0f), Vec3(0.12f, 2.6f, 0.5f), green);
    b.addBox(W(-2.65f, 1.3f, -2.0f), Vec3(0.12f, 2.6f, 0.5f), green);

    // chhajja: hari-safed dhaariyan
    for (int k = 0; k < 5; k++) {
        Vec3 c = (k % 2 == 0) ? green : white;
        b.addBox(W(-12.0f + 4.0f * k, 3.4f, -1.0f), Vec3(4.0f, 0.2f, 2.0f), c);
    }

    // board
    addSignText(b, "HEALTH & SUPPLY", W(-4, 4.3f, -2.0f), 0.19f, 0, dkGreen);

    // baayein ki deewar par khidkiyan
    for (int k = 0; k < 3; k++)
        b.addBox(W(-14.03f, 2.2f, -4.5f - 3.5f * k), Vec3(0.06f, 1.6f, 2.0f), glass);

    // chhat: hara cross, AC
    b.addBox(W(-12, 6.2f, -8), Vec3(0.3f, 2.0f, 0.3f), metal);
    b.addBox(W(-12, 8.6f, -7.8f), Vec3(1.0f, 3.2f, 0.4f), Vec3(0.10f, 0.78f, 0.35f));
    b.addBox(W(-12, 8.6f, -7.8f), Vec3(3.2f, 1.0f, 0.4f), Vec3(0.10f, 0.78f, 0.35f));
    b.addBox(W(-2, 5.8f, -10), Vec3(3.0f, 1.0f, 2.0f), metal);
    b.addBox(W(2, 5.6f, -6), Vec3(2.0f, 0.7f, 1.6f), metal);

    // ---- Godown: x 6 se 14.5, z -14 se -2, 6.5 m ----
    b.addBox(W(10.25f, 3.25f, -8), Vec3(8.5f, 6.5f, 12.0f), whGray);
    b.addBox(W(10.25f, 6.7f, -8), Vec3(9.0f, 0.4f, 12.4f), roof);
    col.addBox(W(10.25f, 0, -8), 8.5f, 6.5f, 12.0f);
    b.addBox(W(10.25f, 1.7f, -1.97f), Vec3(5.0f, 3.4f, 0.08f), Vec3(0.55f, 0.60f, 0.58f));
    for (int k = 0; k < 6; k++)
        b.addBox(W(10.25f, 0.6f + 0.55f * k, -1.9f), Vec3(5.0f, 0.06f, 0.06f), Vec3(0.40f, 0.44f, 0.42f));
    b.addBox(W(10.25f, 0.1f, -1.0f), Vec3(6.0f, 0.2f, 2.0f), Vec3(0.55f, 0.55f, 0.58f));
    b.addBox(W(10.25f, 5.4f, -1.94f), Vec3(4.0f, 0.5f, 0.06f), green);

    // ---- Saamne lot: asphalt, gaadiyan, van, crates ----
    b.addQuad(W(-14, 0.04f, 15), W(14.5f, 0.04f, 15), W(14.5f, 0.04f, 2), W(-14, 0.04f, 2), asphalt);
    for (int k = 0; k < 3; k++) {
        float lx = -12.0f + 6.0f * k;
        b.addQuad(W(lx - 0.06f, 0.06f, 9.0f), W(lx + 0.06f, 0.06f, 9.0f),
                  W(lx + 0.06f, 0.06f, 3.8f), W(lx - 0.06f, 0.06f, 3.8f), lineC);
    }
    addCarModel(b, col, W(-9.0f, 0.0f, 6.5f), Vec3(0.85f, 0.85f, 0.90f), true);
    addCarModel(b, col, W(-3.0f, 0.0f, 6.5f), Vec3(0.30f, 0.40f, 0.80f), true);
    addDeliveryVan(b, col, W(10.25f, 0.0f, 9.0f));
    b.addBox(W(13.0f, 0.5f, 3.0f), Vec3(1.2f, 1.0f, 1.2f), crate);
    b.addBox(W(13.0f, 1.5f, 3.0f), Vec3(1.0f, 1.0f, 1.0f), crate);
    b.addBox(W(11.4f, 0.5f, 3.1f), Vec3(1.2f, 1.0f, 1.2f), crate);
    col.addBox(W(13.0f, 0, 3.0f), 1.3f, 2.0f, 1.3f);
    col.addBox(W(11.4f, 0, 3.1f), 1.3f, 1.0f, 1.3f);

    // =====================================================================
    // ANDAR (lx -13.6..5.6, lz -13.6..-2.4, unchai 4.7 m): andar ki roshni me draw hota hai
    // =====================================================================

    // Zameen (safed, hari patti) aur chhat
    QD(W(-13.6f, 0.03f, -2.4f), W(5.6f, 0.03f, -2.4f), W(5.6f, 0.03f, -13.6f), W(-13.6f, 0.03f, -13.6f), floorC);
    for (int k = 0; k < 6; k++) {
        float x = -12.0f + 3.2f * k;
        QD(W(x - 0.1f, 0.04f, -2.4f), W(x + 0.1f, 0.04f, -2.4f), W(x + 0.1f, 0.04f, -13.6f), W(x - 0.1f, 0.04f, -13.6f), stripeC);
    }
    QD(W(-13.6f, 4.69f, -13.6f), W(5.6f, 4.69f, -13.6f), W(5.6f, 4.69f, -2.4f), W(-13.6f, 4.69f, -2.4f), ceilC);

    // Andar ki deewarein (saamne ki deewar me darwaze ki jagah khali)
    QD(W(-13.6f, 0.03f, -13.59f), W(5.6f, 0.03f, -13.59f), W(5.6f, 4.69f, -13.59f), W(-13.6f, 4.69f, -13.59f), inWall);
    QD(W(-13.59f, 0.03f, -2.4f), W(-13.59f, 0.03f, -13.6f), W(-13.59f, 4.69f, -13.6f), W(-13.59f, 4.69f, -2.4f), inWall);
    QD(W(5.59f, 0.03f, -13.6f), W(5.59f, 0.03f, -2.4f), W(5.59f, 4.69f, -2.4f), W(5.59f, 4.69f, -13.6f), inWall);
    QD(W(-5.3f, 0.03f, -2.41f), W(-13.6f, 0.03f, -2.41f), W(-13.6f, 4.69f, -2.41f), W(-5.3f, 4.69f, -2.41f), inWall);
    QD(W(5.6f, 0.03f, -2.41f), W(-2.7f, 0.03f, -2.41f), W(-2.7f, 4.69f, -2.41f), W(5.6f, 4.69f, -2.41f), inWall);
    QD(W(-2.7f, 2.6f, -2.41f), W(-5.3f, 2.6f, -2.41f), W(-5.3f, 4.69f, -2.41f), W(-2.7f, 4.69f, -2.41f), inWall);
    // Neeche ki hari patti (andar)
    QD(W(-13.6f, 0.03f, -13.58f), W(5.6f, 0.03f, -13.58f), W(5.6f, 0.9f, -13.58f), W(-13.6f, 0.9f, -13.58f), stripeC);
    QD(W(-13.58f, 0.03f, -2.4f), W(-13.58f, 0.03f, -13.6f), W(-13.58f, 0.9f, -13.6f), W(-13.58f, 0.9f, -2.4f), stripeC);
    // Saamne ki shishon ke andar ki taraf (roshni jaisi)
    const float panL[4] = {-12.6f, -9.0f, -1.4f, 2.2f};
    for (float x0 : panL)
        QD(W(x0 + 2.8f, 0.45f, -2.43f), W(x0, 0.45f, -2.43f), W(x0, 3.0f, -2.43f), W(x0 + 2.8f, 3.0f, -2.43f), sky);

    // Chhat ki roshni
    const float lampPos[6][2] = {{-9, -5}, {-9, -11}, {-3, -6}, {-3, -11}, {2, -5}, {2, -11}};
    for (auto& lp : lampPos) I(lp[0], 4.67f, lp[1], 1.0f, 0.06f, 1.0f, lampC);

    // Hara cross (peeche ki deewar par, andar)
    I(-4.0f, 3.5f, -13.55f, 0.5f, 1.6f, 0.06f, Vec3(0.15f, 0.85f, 0.40f));
    I(-4.0f, 3.5f, -13.55f, 1.6f, 0.5f, 0.06f, Vec3(0.15f, 0.85f, 0.40f));

    // Entry mat
    I(-4.0f, 0.05f, -3.3f, 2.0f, 0.03f, 1.2f, dkGreen);

    // Gondola shelves (do taraf saamaan)
    auto gondola = [&](float lx, float lz, float len) {
        IP(lx, lz, len, 1.8f, 0.7f, shelfC);
        int n = (int)(len / 0.7f);
        for (int k = 0; k < n; k++) {
            float x = lx - len * 0.5f + 0.35f + 0.7f * k;
            for (int r = 0; r < 3; r++) {
                Vec3 c1 = prod[(k + r * 2) % 5], c2 = prod[(k + r * 3 + 1) % 5];
                I(x, 0.45f + 0.55f * r, lz + 0.37f, 0.5f, 0.35f, 0.08f, c1);
                I(x, 0.45f + 0.55f * r, lz - 0.37f, 0.5f, 0.35f, 0.08f, c2);
            }
        }
    };
    gondola(-8.5f, -9.0f, 6.0f);
    gondola(-8.5f, -6.0f, 6.0f);
    gondola(-0.5f, -11.0f, 6.0f);

    // Peeche ki deewar ke saath lambi shelf
    IP(-4.0f, -13.3f, 19.0f, 2.2f, 0.5f, shelfC);
    for (int k = 0; k < 26; k++)
        for (int r = 0; r < 3; r++)
            I(-13.2f + 0.7f * k, 0.55f + 0.6f * r, -12.98f, 0.5f, 0.4f, 0.08f, prod[(k + r) % 5]);

    // Pharmacy counter (daayein), aur uske peeche deewar par dawaiyon ki shelf
    IP(3.2f, -7.0f, 0.9f, 1.0f, 4.2f, counterC);
    I(3.2f, 1.06f, -7.0f, 1.0f, 0.06f, 4.3f, dark);
    I(3.0f, 1.25f, -6.0f, 0.4f, 0.3f, 0.4f, dark);                              // register
    IP(5.3f, -7.0f, 0.5f, 2.4f, 4.6f, shelfC);
    for (int k = 0; k < 6; k++)
        for (int r = 0; r < 4; r++)
            I(5.03f, 0.55f + 0.55f * r, -9.0f + 0.7f * k, 0.08f, 0.4f, 0.5f, prod[(k + r) % 5]);
    addSignText(ind, "PHARMACY", W(5.58f, 3.5f, -7.0f), 0.16f, 3, Vec3(0.15f, 0.85f, 0.40f));

    // Fridge (baayein deewar)
    IP(-13.15f, -11.0f, 0.9f, 2.0f, 2.6f, fridgeC);

    // ---- Karmchari ----
    StaffSpec owner;                                   // store malik: counter ke peeche, player ki taraf dekhta hai
    owner.pos = W(4.5f, 0.03f, -7.0f);
    owner.yaw = -1.5708f;
    owner.variant = 4;
    owner.indoor = true;
    owner.lookAtPlayer = true;
    staff.push_back(owner);

    StaffSpec helper;                                  // helper: shelves ke beech ke raaste me tahalta hai
    helper.pos = W(-11.0f, 0.03f, -7.5f);
    helper.patrolTo = W(-6.0f, 0.03f, -7.5f);
    helper.patrol = true;
    helper.variant = 2;
    helper.indoor = true;
    staff.push_back(helper);

    StaffSpec cust;                                    // customer: dusre raaste me ghoomta hai
    cust.pos = W(-3.0f, 0.03f, -9.0f);
    cust.patrolTo = W(1.5f, 0.03f, -9.0f);
    cust.patrol = true;
    cust.variant = 1;
    cust.indoor = true;
    staff.push_back(cust);

    // Panel yahin khulta hai: counter ke saamne, malik ke paas
    places.push_back({"HEALTH & SUPPLY", W(2.0f, 0, -7.0f), 2.4f});
}


// ---------------------------------------------------------------------------
// Gun Store 1: andar se khokhla. Muh -Z (uttar). Dukaan + range ka kamra
// ---------------------------------------------------------------------------

void buildGunStore1(MeshBuilder& b, MeshBuilder& ind, Collision& col, float cx, float cz,
                    std::vector<Place>& places, std::vector<StaffSpec>& staff) {
    const Vec3 brick(0.45f, 0.18f, 0.15f);
    const Vec3 trim(0.12f, 0.10f, 0.10f);
    const Vec3 concrete(0.62f, 0.62f, 0.64f);
    const Vec3 roof(0.25f, 0.26f, 0.30f);
    const Vec3 glass(0.12f, 0.17f, 0.27f);
    const Vec3 steel(0.10f, 0.10f, 0.12f);
    const Vec3 asphalt(0.20f, 0.20f, 0.23f);
    const Vec3 lineC(0.92f, 0.92f, 0.92f);
    const Vec3 metal(0.55f, 0.57f, 0.60f);
    const Vec3 yellow(0.95f, 0.80f, 0.15f);
    const Vec3 red(0.85f, 0.12f, 0.12f);
    const Vec3 white(0.93f, 0.93f, 0.95f);
    const Vec3 dumpster(0.20f, 0.45f, 0.30f);
    const Vec3 signC(1.0f, 0.75f, 0.20f);

    // Andar ke rang
    const Vec3 floorShop(0.45f, 0.33f, 0.22f);
    const Vec3 floorRange(0.52f, 0.52f, 0.55f);
    const Vec3 inWall(0.72f, 0.64f, 0.55f);
    const Vec3 inWallR(0.60f, 0.60f, 0.63f);
    const Vec3 ceilC(0.92f, 0.92f, 0.93f);
    const Vec3 counterC(0.35f, 0.22f, 0.14f);
    const Vec3 glassL(0.55f, 0.75f, 0.85f);
    const Vec3 rackBoard(0.20f, 0.14f, 0.10f);
    const Vec3 darkSteel(0.18f, 0.18f, 0.20f);
    const Vec3 woodGun(0.35f, 0.22f, 0.12f);
    const Vec3 lampC(1.40f, 1.30f, 1.00f);
    const Vec3 crateC(0.55f, 0.42f, 0.25f);
    const Vec3 sky(0.75f, 0.88f, 1.00f);
    const Vec3 divC(0.60f, 0.60f, 0.65f);
    const Vec3 prod[5] = {
        Vec3(0.95f, 0.35f, 0.35f), Vec3(0.30f, 0.65f, 0.95f), Vec3(0.95f, 0.85f, 0.25f),
        Vec3(0.35f, 0.80f, 0.50f), Vec3(0.90f, 0.90f, 0.95f)
    };

    // 180 degree ghumi hui imaarat: local +Z (darwaza) = world -Z (uttar)
    auto W = [&](float lx, float y, float lz) { return Vec3(cx - lx, y, cz - lz); };
    auto B = [&](float lx, float y, float lz, float sx, float sy, float sz, Vec3 c) {
        b.addBox(W(lx, y, lz), Vec3(sx, sy, sz), c);
    };
    auto C = [&](float lx, float lz, float sx, float sy, float sz) {
        col.addBox(W(lx, 0.0f, lz), sx, sy, sz);
    };
    auto I = [&](float lx, float y, float lz, float sx, float sy, float sz, Vec3 c) {
        ind.addBox(W(lx, y, lz), Vec3(sx, sy, sz), c);
    };
    auto IP = [&](float lx, float lz, float sx, float sy, float sz, Vec3 c) {
        I(lx, 0.03f + sy * 0.5f, lz, sx, sy, sz, c);
        C(lx, lz, sx, sy, sz);
    };
    auto QD = [&](Vec3 a, Vec3 b2, Vec3 c2, Vec3 d, Vec3 col2) {            // dono taraf se dikhne wala chaukor
        ind.addQuad(a, b2, c2, d, col2);
        ind.addQuad(d, c2, b2, a, col2);
    };
    auto wz = [&](float x0, float x1, float y0, float y1, float z, Vec3 c) {   // lz = z par khadi andar ki deewar
        QD(W(x0, y0, z), W(x1, y0, z), W(x1, y1, z), W(x0, y1, z), c);
    };
    auto wx = [&](float x, float z0, float z1, float y0, float y1, Vec3 c) {   // lx = x par khadi andar ki deewar
        QD(W(x, y0, z0), W(x, y0, z1), W(x, y1, z1), W(x, y1, z0), c);
    };

    // =====================================================================
    // BAHAR
    // =====================================================================

    // ---- Dukaan: lx -13..5, lz -14..-2, 5.2 m. Darwaza lx -7.5..-5.5. Daayein deewar me archway (lz -9.25..-6.75) ----
    B(-10.25f, 2.6f, -2.2f, 5.5f, 5.2f, 0.4f, brick);          // saamne baayein
    B(-0.25f, 2.6f, -2.2f, 10.5f, 5.2f, 0.4f, brick);          // saamne daayein
    B(-6.5f, 3.8f, -2.2f, 2.0f, 2.8f, 0.4f, brick);            // darwaze ke upar
    B(-4.0f, 2.6f, -13.8f, 18.0f, 5.2f, 0.4f, brick);          // peeche
    B(-12.8f, 2.6f, -8.0f, 0.4f, 5.2f, 12.0f, brick);          // baayein
    B(4.8f, 2.6f, -11.625f, 0.4f, 5.2f, 4.75f, brick);         // daayein (range ki taraf)
    B(4.8f, 2.6f, -4.375f, 0.4f, 5.2f, 4.75f, brick);
    B(4.8f, 3.8f, -8.0f, 0.4f, 2.8f, 2.5f, brick);             // archway ke upar
    B(-4.0f, 5.05f, -8.0f, 18.0f, 0.3f, 12.0f, brick);         // chhat
    B(-4.0f, 5.25f, -8.0f, 18.4f, 0.3f, 12.4f, trim);
    B(-4.0f, 5.5f, -8.0f, 19.0f, 0.4f, 13.0f, roof);

    C(-10.25f, -2.2f, 5.5f, 5.2f, 0.4f);
    C(-0.25f, -2.2f, 10.5f, 5.2f, 0.4f);
    C(-4.0f, -13.8f, 18.0f, 5.2f, 0.4f);
    C(-12.8f, -8.0f, 0.4f, 5.2f, 12.0f);
    C(4.8f, -11.625f, 0.4f, 5.2f, 4.75f);
    C(4.8f, -4.375f, 0.4f, 5.2f, 4.75f);
    col.addBox(W(-4.0f, 4.9f, -8.0f), 18.0f, 0.3f, 12.0f);     // chhat (sirf camera ko rokti hai)

    // ---- Range: lx 5..14.5, lz -14..-2, 4.2 m ----
    B(9.75f, 2.1f, -2.2f, 9.5f, 4.2f, 0.4f, concrete);          // saamne (nishane wali deewar)
    B(9.75f, 2.1f, -13.8f, 9.5f, 4.2f, 0.4f, concrete);         // peeche
    B(14.3f, 2.1f, -8.0f, 0.4f, 4.2f, 12.0f, concrete);         // daayein
    B(9.75f, 4.05f, -8.0f, 9.5f, 0.3f, 12.0f, concrete);        // chhat
    B(9.75f, 4.4f, -8.0f, 10.0f, 0.4f, 12.4f, roof);
    C(9.75f, -2.2f, 9.5f, 4.2f, 0.4f);
    C(9.75f, -13.8f, 9.5f, 4.2f, 0.4f);
    C(14.3f, -8.0f, 0.4f, 4.2f, 12.0f);
    col.addBox(W(9.75f, 3.9f, -8.0f), 9.5f, 0.3f, 12.0f);

    // Nishane ke chhalle (range ki saamne ki deewar par, bahar)
    const float ringSize[5] = {3.2f, 2.5f, 1.8f, 1.1f, 0.5f};
    const Vec3 ringCol[5] = {red, white, red, white, red};
    for (int i = 0; i < 5; i++)
        B(9.75f, 2.4f, -1.97f + 0.015f * i, ringSize[i], ringSize[i], 0.03f, ringCol[i]);

    // ---- Darwaze ka frame, khula patta, salaakhedaar khidkiyan ----
    B(-7.55f, 1.2f, -2.2f, 0.1f, 2.4f, 0.5f, steel);
    B(-5.45f, 1.2f, -2.2f, 0.1f, 2.4f, 0.5f, steel);
    I(-7.6f, 1.2f, -3.15f, 0.08f, 2.4f, 1.5f, steel);          // darwaze ka patta, andar ki taraf khula
    const float winX[3] = {-11.0f, -2.0f, 2.6f};
    for (float x : winX) {
        B(x, 2.2f, -1.97f, 3.0f, 1.8f, 0.06f, glass);
        for (int k = 0; k < 6; k++)
            B(x - 1.25f + 0.5f * k, 2.2f, -1.88f, 0.08f, 1.9f, 0.08f, steel);
    }

    // Chhajja
    B(-4, 3.2f, -1.1f, 18.0f, 0.25f, 1.8f, trim);
    for (int s = 0; s < 2; s++) {
        float px = (s == 0) ? -12.5f : 4.5f;
        B(px, 1.6f, -0.3f, 0.15f, 3.2f, 0.15f, metal);
        C(px, -0.3f, 0.3f, 3.2f, 0.3f);
    }

    // Board: kaali patti par peela "GUN STORE"
    B(-4, 4.4f, -1.95f, 17.6f, 1.6f, 0.1f, Vec3(0.08f, 0.06f, 0.06f));
    addSignText(b, "GUN STORE", W(-4, 4.4f, -1.9f), 0.20f, 2, signC);

    // Chhat par AC, antenna
    B(-8, 6.1f, -9, 3.0f, 1.0f, 2.0f, metal);
    B(-1, 5.9f, -6, 2.0f, 0.7f, 1.6f, metal);
    B(2, 7.7f, -11, 0.15f, 4.0f, 0.15f, roof);

    // ---- Saamne lot: asphalt, lakeeren, bollard, kachre ka dabba ----
    b.addQuad(W(-13, 0.04f, 15), W(14.5f, 0.04f, 15), W(14.5f, 0.04f, 2), W(-13, 0.04f, 2), asphalt);
    const float stallX[3] = {-11.5f, -6.5f, -0.5f};
    for (float lx : stallX)
        b.addQuad(W(lx - 0.06f, 0.06f, 11.0f), W(lx + 0.06f, 0.06f, 11.0f),
                  W(lx + 0.06f, 0.06f, 4.0f), W(lx - 0.06f, 0.06f, 4.0f), lineC);
    const float bolX[4] = {-12.0f, -10.0f, -3.0f, -1.0f};
    for (float x : bolX) {
        B(x, 0.5f, 1.5f, 0.3f, 1.0f, 0.3f, yellow);
        C(x, 1.5f, 0.4f, 1.0f, 0.4f);
    }
    B(11.0f, 0.65f, 11.0f, 2.2f, 1.3f, 1.2f, dumpster);
    B(11.0f, 1.35f, 11.0f, 2.3f, 0.1f, 1.3f, steel);
    C(11.0f, 11.0f, 2.2f, 1.4f, 1.2f);

    // =====================================================================
    // ANDAR (andar ki roshni me draw hota hai)
    // =====================================================================

    // ---- Dukaan: lx -12.6..4.6, lz -13.6..-2.4, unchai 4.9 ----
    const float H1 = 4.89f;
    QD(W(-12.6f, 0.03f, -2.4f), W(4.6f, 0.03f, -2.4f), W(4.6f, 0.03f, -13.6f), W(-12.6f, 0.03f, -13.6f), floorShop);
    QD(W(-12.6f, H1, -13.6f), W(4.6f, H1, -13.6f), W(4.6f, H1, -2.4f), W(-12.6f, H1, -2.4f), ceilC);
    wz(-12.6f, 4.6f, 0.03f, H1, -13.59f, inWall);               // peeche
    wx(-12.59f, -13.6f, -2.4f, 0.03f, H1, inWall);              // baayein
    wz(-12.6f, -7.5f, 0.03f, H1, -2.41f, inWall);               // saamne baayein
    wz(-5.5f, 4.6f, 0.03f, H1, -2.41f, inWall);                 // saamne daayein
    wz(-7.5f, -5.5f, 2.4f, H1, -2.41f, inWall);                 // darwaze ke upar
    wx(4.59f, -13.6f, -9.25f, 0.03f, H1, inWall);               // daayein (archway ke dono taraf)
    wx(4.59f, -6.75f, -2.4f, 0.03f, H1, inWall);
    wx(4.59f, -9.25f, -6.75f, 2.4f, H1, inWall);                // archway ke upar
    addSignText(ind, "RANGE", W(4.58f, 3.7f, -8.0f), 0.14f, 1, signC);

    // Saamne ki shishon ke andar ki taraf (roshni jaisi)
    wz(-12.5f, -9.5f, 1.3f, 3.1f, -2.43f, sky);
    wz(-3.5f, -0.5f, 1.3f, 3.1f, -2.43f, sky);
    wz(1.1f, 4.1f, 1.3f, 3.1f, -2.43f, sky);

    // Chhat ki roshni
    const float lamp1[5][2] = {{-8, -6}, {-3, -6}, {-8, -11}, {-2, -11}, {2.5f, -7}};
    for (auto& lp : lamp1) I(lp[0], 4.86f, lp[1], 0.9f, 0.06f, 0.9f, lampC);

    // Counter (beech me), peeche dukaandaar
    IP(-1.5f, -9.5f, 7.0f, 1.1f, 1.0f, counterC);
    I(-1.5f, 1.16f, -9.5f, 7.0f, 0.06f, 1.0f, glassL);
    I(1.0f, 1.35f, -9.6f, 0.5f, 0.3f, 0.4f, darkSteel);         // register

    // Peeche ki deewar par rack (slim dabbe)
    I(-4.0f, 2.4f, -13.5f, 14.0f, 1.6f, 0.08f, rackBoard);
    for (int r = 0; r < 3; r++)
        for (int k = 0; k < 8; k++)
            I(-10.5f + 1.75f * k + 0.3f * (r % 2), 1.9f + 0.45f * r, -13.4f, 1.3f, 0.10f, 0.10f,
              ((k + r) % 2) ? darkSteel : woodGun);

    // Baayein deewar: shishe ke display case
    IP(-12.0f, -8.0f, 1.0f, 1.1f, 7.0f, counterC);
    I(-12.0f, 1.16f, -8.0f, 1.0f, 0.06f, 7.0f, glassL);
    for (int k = 0; k < 6; k++) I(-12.0f, 1.28f, -5.0f - 1.0f * k, 0.5f, 0.12f, 0.3f, darkSteel);

    // Daayein deewar: ammo shelves (archway ke dono taraf)
    IP(4.0f, -11.5f, 1.0f, 2.2f, 3.6f, counterC);
    for (int k = 0; k < 5; k++)
        for (int r = 0; r < 4; r++)
            I(3.45f, 0.55f + 0.5f * r, -13.0f + 0.7f * k, 0.08f, 0.35f, 0.5f, prod[(k + r) % 5]);
    IP(4.0f, -4.2f, 1.0f, 2.2f, 3.0f, counterC);
    for (int k = 0; k < 4; k++)
        for (int r = 0; r < 4; r++)
            I(3.45f, 0.55f + 0.5f * r, -5.4f + 0.7f * k, 0.08f, 0.35f, 0.5f, prod[(k + r + 2) % 5]);

    // Do display table
    IP(-9.8f, -11.0f, 2.0f, 0.9f, 1.4f, counterC);
    I(-9.8f, 1.15f, -11.0f, 1.0f, 0.5f, 0.8f, crateC);
    IP(-3.0f, -4.6f, 1.6f, 0.9f, 1.2f, counterC);
    I(-3.0f, 1.12f, -4.6f, 0.6f, 0.4f, 0.5f, prod[1]);
    I(-2.4f, 1.1f, -4.6f, 0.4f, 0.35f, 0.4f, prod[3]);

    // Poster (baayein deewar par)
    I(-12.55f, 2.3f, -11.0f, 0.04f, 1.2f, 1.2f, white);
    I(-12.53f, 2.3f, -11.0f, 0.04f, 0.8f, 0.8f, red);
    I(-12.51f, 2.3f, -11.0f, 0.04f, 0.4f, 0.4f, white);

    // ---- Range: lx 5..14.1, lz -13.6..-2.4, unchai 3.9 ----
    const float H2 = 3.89f;
    QD(W(5.0f, 0.03f, -2.4f), W(14.1f, 0.03f, -2.4f), W(14.1f, 0.03f, -13.6f), W(5.0f, 0.03f, -13.6f), floorRange);
    QD(W(5.0f, H2, -13.6f), W(14.1f, H2, -13.6f), W(14.1f, H2, -2.4f), W(5.0f, H2, -2.4f), ceilC);
    wz(5.0f, 14.1f, 0.03f, H2, -13.59f, inWallR);               // peeche
    wz(5.0f, 14.1f, 0.03f, H2, -2.41f, inWallR);                // saamne
    wx(14.09f, -13.6f, -2.4f, 0.03f, H2, inWallR);              // daayein (nishane yahan)
    wx(5.01f, -13.6f, -9.25f, 0.03f, H2, inWallR);              // baayein (shop ki deewar ka range wala chehra)
    wx(5.01f, -6.75f, -2.4f, 0.03f, H2, inWallR);
    wx(5.01f, -9.25f, -6.75f, 2.4f, H2, inWallR);

    const float lampR[3][2] = {{7.5f, -8}, {11.0f, -8}, {9.0f, -11.5f}};
    for (auto& lp : lampR) I(lp[0], 3.86f, lp[1], 0.9f, 0.06f, 0.9f, lampC);

    // Teen lane: dividers, aage ke benches (beech wali lane khuli rahegi, archway ke saamne)
    const float divZ[4] = {-12.5f, -9.5f, -6.5f, -3.5f};
    for (float z : divZ) IP(6.75f, z, 2.5f, 1.3f, 0.12f, divC);
    IP(8.2f, -11.0f, 0.5f, 1.0f, 2.4f, counterC);
    IP(8.2f, -5.0f, 0.5f, 1.0f, 2.4f, counterC);
    const float laneZ[3] = {-11.0f, -8.0f, -5.0f};
    for (float z : laneZ) {
        wz(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, floorRange);            // (khali, sirf barabari ke liye)
        QD(W(8.6f, 0.04f, z - 0.05f), W(13.9f, 0.04f, z - 0.05f), W(13.9f, 0.04f, z + 0.05f), W(8.6f, 0.04f, z + 0.05f), yellow);
        // Door ka nishana: stand + chhalle
        I(13.7f, 0.9f, z, 0.1f, 1.8f, 0.1f, woodGun);
        const float rs[4] = {1.3f, 1.0f, 0.7f, 0.4f};
        for (int i = 0; i < 4; i++)
            I(13.9f - 0.01f * i, 1.5f, z, 0.04f, rs[i], rs[i], (i % 2) ? white : red);
    }

    // ---- Karmchari ----
    StaffSpec keeper;                                  // dukaandaar: counter ke peeche, player ki taraf dekhta hai
    keeper.pos = W(-1.5f, 0.03f, -11.0f);
    keeper.yaw = 3.14159265f;
    keeper.variant = 5;
    keeper.indoor = true;
    keeper.lookAtPlayer = true;
    staff.push_back(keeper);

    // Panel yahin khulta hai: counter ke saamne
    places.push_back({"GUN STORE", W(-1.5f, 0, -7.7f), 2.4f});
}

// ---------------------------------------------------------------------------
// Gun Store 2: lakdi ki purani dukaan, andar se khokhli. Muh +X (purab).
// ---------------------------------------------------------------------------

void buildGunStore2(MeshBuilder& b, MeshBuilder& ind, Collision& col, float px, float pz, float gy,
                    std::vector<Place>& places, std::vector<StaffSpec>& staff) {
    const Vec3 wood(0.45f, 0.30f, 0.18f);
    const Vec3 wood2(0.38f, 0.25f, 0.14f);
    const Vec3 darkWood(0.28f, 0.18f, 0.10f);
    const Vec3 stone(0.50f, 0.50f, 0.52f);
    const Vec3 roofc(0.30f, 0.22f, 0.16f);
    const Vec3 glass(0.12f, 0.17f, 0.27f);
    const Vec3 doorc(0.18f, 0.10f, 0.07f);
    const Vec3 boardc(0.10f, 0.07f, 0.05f);
    const Vec3 cream(0.95f, 0.88f, 0.65f);
    const Vec3 dirt(0.52f, 0.42f, 0.28f);
    const Vec3 barrel(0.40f, 0.26f, 0.14f);
    const Vec3 crate(0.60f, 0.45f, 0.25f);
    const Vec3 tank(0.50f, 0.36f, 0.22f);

    // Andar ke rang
    const Vec3 floorC(0.45f, 0.30f, 0.18f);
    const Vec3 plank(0.38f, 0.25f, 0.14f);
    const Vec3 inWall(0.72f, 0.55f, 0.38f);
    const Vec3 ceilC(0.55f, 0.40f, 0.26f);
    const Vec3 counterC(0.32f, 0.20f, 0.12f);
    const Vec3 rackBoard(0.20f, 0.14f, 0.10f);
    const Vec3 darkSteel(0.18f, 0.18f, 0.20f);
    const Vec3 woodGun(0.35f, 0.22f, 0.12f);
    const Vec3 lampC(1.40f, 1.20f, 0.80f);
    const Vec3 sky(0.75f, 0.88f, 1.00f);
    const Vec3 white(0.93f, 0.93f, 0.95f);
    const Vec3 red(0.85f, 0.12f, 0.12f);
    const Vec3 prod[5] = {
        Vec3(0.95f, 0.35f, 0.35f), Vec3(0.30f, 0.65f, 0.95f), Vec3(0.95f, 0.85f, 0.25f),
        Vec3(0.35f, 0.80f, 0.50f), Vec3(0.90f, 0.90f, 0.95f)
    };

    // Local: lx = daayein (viewer ke), lz = aage (dukaan ka muh). World: +lz = +X (purab), +lx = -Z.
    auto W = [&](float lx, float y, float lz) { return Vec3(px + lz, gy + y, pz - lx); };
    auto B = [&](float lx, float y, float lz, float sx, float sy, float sz, Vec3 c) {
        b.addBox(W(lx, y, lz), Vec3(sz, sy, sx), c);
    };
    auto C = [&](float lx, float lz, float sx, float sy, float sz) {
        col.addBox(W(lx, 0.0f, lz), sz, sy, sx);
    };
    auto I = [&](float lx, float y, float lz, float sx, float sy, float sz, Vec3 c) {
        ind.addBox(W(lx, y, lz), Vec3(sz, sy, sx), c);
    };
    auto IP = [&](float lx, float lz, float sx, float sy, float sz, Vec3 c) {
        I(lx, 0.03f + sy * 0.5f, lz, sx, sy, sz, c);
        C(lx, lz, sx, sy, sz);
    };
    auto QD = [&](Vec3 a, Vec3 b2, Vec3 c2, Vec3 d, Vec3 col2) {
        ind.addQuad(a, b2, c2, d, col2);
        ind.addQuad(d, c2, b2, a, col2);
    };
    auto wz = [&](float x0, float x1, float y0, float y1, float z, Vec3 c) {
        QD(W(x0, y0, z), W(x1, y0, z), W(x1, y1, z), W(x0, y1, z), c);
    };
    auto wx = [&](float x, float z0, float z1, float y0, float y1, Vec3 c) {
        QD(W(x, y0, z0), W(x, y0, z1), W(x, y1, z1), W(x, y1, z0), c);
    };

    // ---- Neev ----
    B(0, -1.0f, -11.5f, 21.4f, 2.0f, 12.0f, stone);

    // ---- Imaarat: lx -10.2..10.2, lz -17..-6. Saamne "false front" 6.8 m (darwaza lx -1.1..1.1), baaki 4.6 m ----
    B(-5.65f, 3.4f, -6.25f, 9.1f, 6.8f, 0.5f, wood);             // saamne baayein
    B(5.65f, 3.4f, -6.25f, 9.1f, 6.8f, 0.5f, wood);              // saamne daayein
    B(0.0f, 4.65f, -6.25f, 2.2f, 4.3f, 0.5f, wood);              // darwaze ke upar
    B(0, 2.3f, -16.8f, 20.8f, 4.6f, 0.4f, wood);                 // peeche
    B(-10.2f, 2.3f, -11.5f, 0.4f, 4.6f, 11.0f, wood);            // baayein
    B(10.2f, 2.3f, -11.5f, 0.4f, 4.6f, 11.0f, wood);             // daayein
    B(0, 4.75f, -11.5f, 21.2f, 0.3f, 11.8f, roofc);              // chhat

    C(-5.65f, -6.25f, 9.1f, 6.8f, 0.5f);
    C(5.65f, -6.25f, 9.1f, 6.8f, 0.5f);
    C(0, -16.8f, 20.8f, 4.6f, 0.4f);
    C(-10.2f, -11.5f, 0.4f, 4.6f, 11.0f);
    C(10.2f, -11.5f, 0.4f, 4.6f, 11.0f);
    col.addBox(W(0, 4.6f, -11.5f), 11.8f, 0.3f, 21.2f);          // chhat (sirf camera ko rokti hai)

    // Takhton ki lakeeren (saamne). Darwaze ki jagah (neeche) khali
    for (int k = 0; k < 10; k++) {
        float y = 0.6f + 0.62f * k;
        if (y < 2.55f) {
            B(-5.65f, y, -5.97f, 9.1f, 0.05f, 0.05f, darkWood);
            B(5.65f, y, -5.97f, 9.1f, 0.05f, 0.05f, darkWood);
        } else {
            B(0, y, -5.97f, 20.4f, 0.05f, 0.05f, darkWood);
        }
    }

    // Darwaze ka frame, khula patta, khidkiyan
    B(-1.15f, 1.25f, -6.25f, 0.12f, 2.5f, 0.6f, wood2);
    B(1.15f, 1.25f, -6.25f, 0.12f, 2.5f, 0.6f, wood2);
    I(-1.2f, 1.2f, -7.4f, 0.08f, 2.4f, 1.8f, doorc);             // darwaze ka patta, andar ki taraf khula
    B(-6.0f, 1.8f, -5.95f, 3.0f, 1.6f, 0.08f, glass);
    B(6.0f, 1.8f, -5.95f, 3.0f, 1.6f, 0.08f, glass);
    B(-10.43f, 2.3f, -9.0f, 0.06f, 1.4f, 1.6f, glass);
    B(-10.43f, 2.3f, -13.5f, 0.06f, 1.4f, 1.6f, glass);
    B(10.43f, 2.3f, -9.0f, 0.06f, 1.4f, 1.6f, glass);
    B(10.43f, 2.3f, -13.5f, 0.06f, 1.4f, 1.6f, glass);

    // Board: kaali patti par "GUN STORE"
    B(0, 6.0f, -5.95f, 14.0f, 1.5f, 0.12f, boardc);
    addSignText(b, "GUN STORE", W(0, 6.0f, -5.89f), 0.20f, 1, cream);

    // ---- Porch ----
    B(0, 0.15f, -4.0f, 21.0f, 0.3f, 4.0f, wood2);
    const float postX[5] = {-9.0f, -4.5f, 0.0f, 4.5f, 9.0f};
    for (float x : postX) {
        B(x, 2.2f, -2.3f, 0.3f, 4.4f, 0.3f, wood2);
        C(x, -2.3f, 0.4f, 4.4f, 0.4f);
    }
    B(0, 4.5f, -3.8f, 21.0f, 0.25f, 4.4f, roofc);
    B(-6.0f, 0.9f, -2.2f, 8.0f, 0.12f, 0.12f, wood2);
    B(6.0f, 0.9f, -2.2f, 8.0f, 0.12f, 0.12f, wood2);
    B(0, 0.1f, -1.6f, 5.0f, 0.2f, 1.2f, wood2);

    // ---- Saamne mitti ka lot, hitching rail, barrels, crates ----
    b.addQuad(W(-14, 0.05f, 16), W(14, 0.05f, 16), W(14, 0.05f, -2), W(-14, 0.05f, -2), dirt);
    B(-8.0f, 0.9f, 3.0f, 5.0f, 0.12f, 0.12f, wood2);
    B(-10.4f, 0.6f, 3.0f, 0.2f, 1.2f, 0.2f, wood2);
    B(-5.6f, 0.6f, 3.0f, 0.2f, 1.2f, 0.2f, wood2);
    B(-8.5f, 0.55f, -0.6f, 0.9f, 1.1f, 0.9f, barrel);
    B(-7.4f, 0.55f, -0.9f, 0.9f, 1.1f, 0.9f, barrel);
    C(-8.5f, -0.6f, 1.0f, 1.1f, 1.0f);
    C(-7.4f, -0.9f, 1.0f, 1.1f, 1.0f);
    B(8.5f, 0.5f, -0.8f, 1.2f, 1.0f, 1.2f, crate);
    B(8.5f, 1.5f, -0.8f, 1.0f, 1.0f, 1.0f, crate);
    C(8.5f, -0.8f, 1.3f, 2.0f, 1.3f);

    // ---- Paani ki tanki tower ----
    for (int sx = -1; sx <= 1; sx += 2)
        for (int sz = -1; sz <= 1; sz += 2)
            B(14.5f + 1.2f * sx, 3.0f, -12.0f + 1.2f * sz, 0.2f, 6.0f, 0.2f, wood2);
    B(14.5f, 6.8f, -12.0f, 3.2f, 2.4f, 3.2f, tank);
    B(14.5f, 8.2f, -12.0f, 3.6f, 0.3f, 3.6f, roofc);
    C(14.5f, -12.0f, 3.0f, 6.0f, 3.0f);

    // =====================================================================
    // ANDAR: lx -10..10, lz -16.6..-6.5, unchai 4.6 (andar ki roshni me draw hota hai)
    // =====================================================================
    const float H = 4.59f;
    QD(W(-10, 0.03f, -6.5f), W(10, 0.03f, -6.5f), W(10, 0.03f, -16.6f), W(-10, 0.03f, -16.6f), floorC);
    for (int k = 1; k < 20; k++) {
        float x = -10.0f + k;
        QD(W(x - 0.02f, 0.04f, -6.5f), W(x + 0.02f, 0.04f, -6.5f), W(x + 0.02f, 0.04f, -16.6f),
           W(x - 0.02f, 0.04f, -16.6f), plank);
    }
    QD(W(-10, H, -16.6f), W(10, H, -16.6f), W(10, H, -6.5f), W(-10, H, -6.5f), ceilC);
    wz(-10, 10, 0.03f, H, -16.59f, inWall);                      // peeche
    wx(-9.99f, -16.6f, -6.5f, 0.03f, H, inWall);                 // baayein
    wx(9.99f, -16.6f, -6.5f, 0.03f, H, inWall);                  // daayein
    wz(-10, -1.1f, 0.03f, H, -6.51f, inWall);                    // saamne baayein
    wz(1.1f, 10, 0.03f, H, -6.51f, inWall);                      // saamne daayein
    wz(-1.1f, 1.1f, 2.5f, H, -6.51f, inWall);                    // darwaze ke upar
    wz(-7.5f, -4.5f, 1.0f, 2.6f, -6.52f, sky);                   // andar se khidkiyan
    wz(4.5f, 7.5f, 1.0f, 2.6f, -6.52f, sky);

    // Latakti laltainein
    const float lan[3][2] = {{-5, -9}, {5, -9}, {0, -13}};
    for (auto& lp : lan) {
        I(lp[0], 4.55f, lp[1], 0.06f, 0.3f, 0.06f, darkSteel);   // zanjeer
        I(lp[0], 4.2f, lp[1], 0.3f, 0.4f, 0.3f, lampC);
    }

    // Counter, peeche dukaandaar
    IP(0.0f, -10.0f, 8.0f, 1.1f, 1.0f, counterC);
    I(0.0f, 1.16f, -10.0f, 8.2f, 0.06f, 1.2f, wood2);
    I(2.5f, 1.35f, -10.1f, 0.5f, 0.3f, 0.4f, darkSteel);         // register

    // Peeche ki deewar par rack
    I(0.0f, 2.6f, -16.45f, 16.0f, 1.8f, 0.08f, rackBoard);
    for (int r = 0; r < 3; r++)
        for (int k = 0; k < 9; k++)
            I(-8.0f + 2.0f * k + 0.4f * (r % 2), 1.95f + 0.5f * r, -16.35f, 1.4f, 0.10f, 0.10f,
              ((k + r) % 2) ? darkSteel : woodGun);

    // Baayein deewar: shelves
    IP(-9.4f, -12.0f, 1.0f, 2.2f, 6.0f, wood2);
    for (int k = 0; k < 8; k++)
        for (int r = 0; r < 4; r++)
            I(-8.85f, 0.55f + 0.5f * r, -14.65f + 0.7f * k, 0.08f, 0.35f, 0.5f, prod[(k + r) % 5]);

    // Daayein: barrels, crates, stove
    IP(9.2f, -8.5f, 1.0f, 1.1f, 1.0f, barrel);
    IP(9.2f, -10.0f, 1.0f, 1.1f, 1.0f, barrel);
    IP(9.2f, -11.8f, 1.2f, 1.0f, 1.2f, crate);
    I(9.2f, 1.5f, -11.8f, 1.0f, 1.0f, 1.0f, crate);
    IP(8.6f, -14.0f, 0.9f, 1.6f, 0.9f, darkSteel);               // stove
    I(8.6f, 3.3f, -14.0f, 0.25f, 3.0f, 0.25f, darkSteel);        // chimney

    // Table aur do kursi (peeche-baayein)
    IP(-6.5f, -13.5f, 1.4f, 0.8f, 1.0f, wood);
    IP(-7.8f, -13.5f, 0.45f, 0.9f, 0.45f, wood2);
    IP(-5.2f, -13.5f, 0.45f, 0.9f, 0.45f, wood2);

    // Daayein deewar par poster
    I(9.95f, 2.2f, -12.0f, 0.04f, 1.0f, 0.8f, white);
    I(9.93f, 2.2f, -12.0f, 0.04f, 0.6f, 0.5f, red);

    // ---- Karmchari ----
    StaffSpec keeper;                                  // dukaandaar: counter ke peeche, player ki taraf dekhta hai
    keeper.pos = W(0.0f, 0.03f, -11.8f);
    keeper.yaw = 1.5708f;                              // +X (purab)
    keeper.variant = 5;
    keeper.indoor = true;
    keeper.lookAtPlayer = true;
    staff.push_back(keeper);

    StaffSpec cust;                                    // customer: counter ke saamne tahalta hai
    cust.pos = W(-7.5f, 0.03f, -8.0f);
    cust.patrolTo = W(7.0f, 0.03f, -8.0f);
    cust.patrol = true;
    cust.variant = 2;
    cust.indoor = true;
    staff.push_back(cust);

    // Panel yahin khulta hai: counter ke saamne
    places.push_back({"GUN STORE", W(0, 0, -8.4f), 2.4f});
}


// ---------------------------------------------------------------------------
// Player ka ghar: aadhunik villa. Muh -X (paschim) ki taraf. Neeche ki manzil andar se khokhli.
// ---------------------------------------------------------------------------

void buildPlayerHome(MeshBuilder& b, MeshBuilder& ind, Collision& col, float px, float pz, float gy,
                     std::vector<Place>& places) {
    const Vec3 wall(0.93f, 0.90f, 0.84f);
    const Vec3 white(0.95f, 0.95f, 0.96f);
    const Vec3 woodC(0.50f, 0.33f, 0.18f);
    const Vec3 wood2(0.38f, 0.25f, 0.14f);
    const Vec3 roofC(0.28f, 0.29f, 0.33f);
    const Vec3 glass(0.12f, 0.17f, 0.27f);
    const Vec3 stone(0.50f, 0.50f, 0.52f);
    const Vec3 metal(0.55f, 0.57f, 0.60f);
    const Vec3 garageC(0.80f, 0.82f, 0.85f);
    const Vec3 grooveC(0.55f, 0.57f, 0.60f);
    const Vec3 lawn(0.30f, 0.62f, 0.30f);
    const Vec3 concrete(0.65f, 0.65f, 0.68f);
    const Vec3 pathC(0.75f, 0.72f, 0.66f);
    const Vec3 hedge(0.18f, 0.45f, 0.22f);
    const Vec3 trunk(0.40f, 0.27f, 0.15f);
    const Vec3 leafA(0.20f, 0.55f, 0.28f);
    const Vec3 leafB(0.16f, 0.48f, 0.26f);
    const Vec3 solar(0.10f, 0.14f, 0.32f);
    const Vec3 plate(0.10f, 0.10f, 0.12f);

    // Andar ke rang
    const Vec3 floorC(0.58f, 0.42f, 0.28f);
    const Vec3 ceilC(0.96f, 0.96f, 0.97f);
    const Vec3 inWall(0.93f, 0.91f, 0.86f);
    const Vec3 sky(0.75f, 0.88f, 1.00f);
    const Vec3 dark(0.06f, 0.06f, 0.08f);
    const Vec3 sofaC(0.30f, 0.40f, 0.55f);
    const Vec3 sofaL(0.40f, 0.52f, 0.68f);
    const Vec3 steel(0.75f, 0.78f, 0.82f);
    const Vec3 lampC(1.40f, 1.30f, 1.00f);
    const Vec3 rugC(0.55f, 0.22f, 0.22f);
    const Vec3 bedC(0.85f, 0.88f, 0.95f);
    const Vec3 blueC(0.30f, 0.45f, 0.70f);

    // Local: lx = daayein (viewer ke), lz = aage (ghar ka muh). World: +lz = -X (paschim), +lx = +Z.
    auto W = [&](float lx, float y, float lz) { return Vec3(px - lz, gy + y, pz + lx); };
    auto B = [&](float lx, float y, float lz, float sx, float sy, float sz, Vec3 c) {
        b.addBox(W(lx, y, lz), Vec3(sz, sy, sx), c);          // size ko world ke hisaab se palto
    };
    auto C = [&](float lx, float lz, float sx, float sy, float sz) {
        col.addBox(W(lx, 0.0f, lz), sz, sy, sx);
    };
    // Andar ki cheezein (andar ki roshni me draw hoti hain)
    auto I = [&](float lx, float y, float lz, float sx, float sy, float sz, Vec3 c) {
        ind.addBox(W(lx, y, lz), Vec3(sz, sy, sx), c);
    };
    auto IP = [&](float lx, float lz, float sx, float sy, float sz, Vec3 c) {   // zameen par rakhi, takkar wali
        I(lx, 0.03f + sy * 0.5f, lz, sx, sy, sz, c);
        C(lx, lz, sx, sy, sz);
    };
    // Dono taraf se dikhne wala chaukor (winding ki galti se gayab na ho)
    auto QD = [&](Vec3 a, Vec3 b2, Vec3 c2, Vec3 d, Vec3 col2) {
        ind.addQuad(a, b2, c2, d, col2);
        ind.addQuad(d, c2, b2, a, col2);
    };

    // ---- Neev ----
    B(0, -1.0f, -12.0f, 22.0f, 2.0f, 13.0f, stone);

    // ---- Neeche ki manzil: lx -10..2, lz -18..-6, 3.4 m. Andar se khokhli, saamne darwaza (lx -3.8..-2.2) ----
    B(-6.9f, 1.7f, -6.2f, 6.2f, 3.4f, 0.4f, wall);               // saamne, baayein
    B(-0.1f, 1.7f, -6.2f, 4.2f, 3.4f, 0.4f, wall);               // saamne, daayein
    B(-3.0f, 2.9f, -6.2f, 1.6f, 1.0f, 0.4f, wall);               // darwaze ke upar
    B(-4.0f, 1.7f, -17.8f, 12.0f, 3.4f, 0.4f, wall);             // peeche
    B(-9.8f, 1.7f, -12.0f, 0.4f, 3.4f, 12.0f, wall);             // baayein
    B(1.8f, 1.7f, -12.0f, 0.4f, 3.4f, 12.0f, wall);              // daayein
    B(-4.0f, 3.25f, -12.0f, 12.0f, 0.3f, 12.0f, wall);           // chhat
    B(-4.0f, 3.5f, -12.0f, 12.4f, 0.2f, 12.4f, roofC);           // chhat ki patti
    C(-6.9f, -6.2f, 6.2f, 3.4f, 0.4f);
    C(-0.1f, -6.2f, 4.2f, 3.4f, 0.4f);
    C(-4.0f, -17.8f, 12.0f, 3.4f, 0.4f);
    C(-9.8f, -12.0f, 0.4f, 3.4f, 12.0f);
    C(1.8f, -12.0f, 0.4f, 3.4f, 12.0f);
    col.addBox(W(-4.0f, 3.1f, -12.0f), 12.0f, 0.3f, 12.0f);       // andar ki chhat (sirf camera ko rokti hai)

    // ---- Upar ki manzil (abhi band, sirf bahar se): lx -10..-1, lz -17..-8.5, 3.0 m ----
    B(-5.5f, 4.9f, -12.75f, 9.0f, 3.0f, 8.5f, white);
    B(-5.5f, 6.5f, -12.75f, 9.4f, 0.25f, 8.9f, roofC);
    B(-5.5f, 4.9f, -8.5f, 6.5f, 2.2f, 0.1f, woodC);
    B(-7.5f, 4.9f, -8.46f, 3.2f, 2.2f, 0.06f, glass);
    B(-3.2f, 4.9f, -8.46f, 3.2f, 2.2f, 0.06f, glass);

    // ---- Garage: lx 2..10, lz -18..-6, 3.0 m ----
    B(6, 1.5f, -12.0f, 8.0f, 3.0f, 12.0f, white);
    B(6, 3.1f, -12.0f, 8.4f, 0.25f, 12.4f, roofC);
    C(6, -12.0f, 8.0f, 3.0f, 12.0f);
    B(6, 1.3f, -5.95f, 5.6f, 2.6f, 0.08f, garageC);
    for (int k = 0; k < 5; k++)
        B(6, 0.4f + 0.5f * k, -5.9f, 5.6f, 0.05f, 0.05f, grooveC);

    // ---- Saamne: darwaze ka frame, khula patta, shishe, chhajja, nameplate ----
    B(-3.85f, 1.2f, -6.2f, 0.12f, 2.4f, 0.5f, woodC);            // frame ke dono khambe
    B(-2.15f, 1.2f, -6.2f, 0.12f, 2.4f, 0.5f, woodC);
    I(-3.9f, 1.2f, -7.2f, 0.08f, 2.4f, 1.6f, woodC);             // darwaze ka patta, andar ki taraf khula
    B(-7.2f, 1.7f, -5.95f, 2.8f, 2.6f, 0.08f, glass);
    B(0.2f, 1.7f, -5.95f, 2.8f, 2.6f, 0.08f, glass);
    B(-3, 3.0f, -4.9f, 3.4f, 0.2f, 2.2f, roofC);

    // ---- Terrace railing ----
    B(-4, 4.25f, -6.1f, 12.2f, 0.1f, 0.1f, metal);
    for (int k = 0; k < 7; k++) B(-10.0f + 2.0f * k, 3.9f, -6.1f, 0.1f, 0.8f, 0.1f, metal);

    // ---- Garage ki chhat par solar panel ----
    for (int r = 0; r < 2; r++)
        for (int k = 0; k < 3; k++)
            B(3.9f + 2.2f * k, 3.30f, -15.0f + 5.0f * r, 1.9f, 0.08f, 3.0f, solar);

    // ---- Lawn, driveway, raasta ----
    b.addQuad(W(-13, 0.05f, 14), W(13, 0.05f, 14), W(13, 0.05f, -6), W(-13, 0.05f, -6), lawn);
    b.addQuad(W(3, 0.07f, 1.5f), W(9, 0.07f, 1.5f), W(9, 0.07f, -6), W(3, 0.07f, -6), concrete);
    b.addQuad(W(-3.8f, 0.07f, 0.0f), W(-2.2f, 0.07f, 0.0f), W(-2.2f, 0.07f, -6), W(-3.8f, 0.07f, -6), pathC);

    // ---- Hedge, ped ----
    B(-12.5f, 0.5f, 2.0f, 1.0f, 1.0f, 16.0f, hedge);
    B(12.5f, 0.5f, 2.0f, 1.0f, 1.0f, 16.0f, hedge);
    C(-12.5f, 2.0f, 1.0f, 1.0f, 16.0f);
    C(12.5f, 2.0f, 1.0f, 1.0f, 16.0f);
    auto tree = [&](float lx, float lz) {
        B(lx, 1.4f, lz, 0.5f, 2.8f, 0.5f, trunk);
        B(lx, 3.6f, lz, 2.6f, 2.2f, 2.6f, leafA);
        B(lx, 4.9f, lz, 1.8f, 1.4f, 1.8f, leafB);
        C(lx, lz, 0.6f, 2.8f, 0.6f);
    };
    tree(-10.0f, 8.0f);
    tree(10.5f, 9.0f);

    // =====================================================================
    // ANDAR (lx -9.6..1.6, lz -17.6..-6.4, unchai 3.1 m): sab andar ki roshni me draw hota hai
    // =====================================================================

    // Zameen, chhat
    QD(W(-9.6f, 0.03f, -6.4f), W(1.6f, 0.03f, -6.4f), W(1.6f, 0.03f, -17.6f), W(-9.6f, 0.03f, -17.6f), floorC);
    QD(W(-9.6f, 3.09f, -17.6f), W(1.6f, 3.09f, -17.6f), W(1.6f, 3.09f, -6.4f), W(-9.6f, 3.09f, -6.4f), ceilC);

    // Andar ki deewarein (saamne wali deewar me darwaze ki jagah khali)
    QD(W(-9.6f, 0.03f, -17.59f), W(1.6f, 0.03f, -17.59f), W(1.6f, 3.09f, -17.59f), W(-9.6f, 3.09f, -17.59f), inWall);   // peeche
    QD(W(-9.59f, 0.03f, -6.4f), W(-9.59f, 0.03f, -17.6f), W(-9.59f, 3.09f, -17.6f), W(-9.59f, 3.09f, -6.4f), inWall);   // baayein
    QD(W(1.59f, 0.03f, -17.6f), W(1.59f, 0.03f, -6.4f), W(1.59f, 3.09f, -6.4f), W(1.59f, 3.09f, -17.6f), inWall);       // daayein
    QD(W(-3.8f, 0.03f, -6.41f), W(-9.6f, 0.03f, -6.41f), W(-9.6f, 3.09f, -6.41f), W(-3.8f, 3.09f, -6.41f), inWall);     // saamne baayein
    QD(W(1.6f, 0.03f, -6.41f), W(-2.2f, 0.03f, -6.41f), W(-2.2f, 3.09f, -6.41f), W(1.6f, 3.09f, -6.41f), inWall);       // saamne daayein
    QD(W(-2.2f, 2.4f, -6.41f), W(-3.8f, 2.4f, -6.41f), W(-3.8f, 3.09f, -6.41f), W(-2.2f, 3.09f, -6.41f), inWall);       // darwaze ke upar

    // Saamne ki bahar wali shishon ke andar ki taraf (roshni jaisi)
    QD(W(-5.8f, 0.45f, -6.425f), W(-8.6f, 0.45f, -6.425f), W(-8.6f, 3.0f, -6.425f), W(-5.8f, 3.0f, -6.425f), sky);
    QD(W(1.6f, 0.45f, -6.425f), W(-1.2f, 0.45f, -6.425f), W(-1.2f, 3.0f, -6.425f), W(1.6f, 3.0f, -6.425f), sky);

    // Chhat ki roshni
    I(-7.0f, 3.07f, -10.0f, 0.8f, 0.06f, 0.8f, lampC);
    I(-2.5f, 3.07f, -12.5f, 0.8f, 0.06f, 0.8f, lampC);
    I(-2.0f, 3.07f, -8.5f, 0.8f, 0.06f, 0.8f, lampC);
    I(-7.5f, 3.07f, -15.5f, 0.8f, 0.06f, 0.8f, lampC);

    // ---- Living room (baayein deewar par TV, sofa uske saamne) ----
    IP(-9.3f, -12.0f, 0.5f, 0.5f, 2.4f, wood2);                               // TV stand
    I(-9.5f, 1.1f, -12.0f, 0.08f, 0.95f, 1.7f, dark);                         // TV
    IP(-6.6f, -12.0f, 0.95f, 0.45f, 2.6f, sofaC);                             // sofa
    I(-6.0f, 0.75f, -12.0f, 0.25f, 0.55f, 2.6f, sofaC);                       // sofa ki peeth
    I(-6.6f, 0.48f, -13.4f, 0.95f, 0.65f, 0.25f, sofaL);
    I(-6.6f, 0.48f, -10.6f, 0.95f, 0.65f, 0.25f, sofaL);
    C(-6.0f, -12.0f, 0.4f, 1.0f, 3.0f);
    IP(-8.0f, -12.0f, 0.7f, 0.4f, 1.4f, wood2);                               // coffee table
    QD(W(-8.8f, 0.04f, -10.0f), W(-5.0f, 0.04f, -10.0f), W(-5.0f, 0.04f, -14.0f), W(-8.8f, 0.04f, -14.0f), rugC);
    IP(-9.1f, -7.3f, 0.5f, 0.4f, 0.5f, Vec3(0.55f, 0.30f, 0.20f));            // gamla
    I(-9.1f, 0.9f, -7.3f, 0.8f, 0.9f, 0.8f, Vec3(0.20f, 0.55f, 0.28f));

    // ---- Kitchen (peeche ki deewar ke saath, daayein) ----
    IP(-1.1f, -17.25f, 2.8f, 0.9f, 0.7f, steel);                              // counter
    I(-1.1f, 0.96f, -17.25f, 2.84f, 0.06f, 0.74f, Vec3(0.20f, 0.20f, 0.22f));
    I(-1.5f, 1.02f, -17.25f, 0.6f, 0.05f, 0.5f, dark);                        // chulha
    I(-0.2f, 1.01f, -17.25f, 0.7f, 0.04f, 0.5f, Vec3(0.70f, 0.72f, 0.75f));   // sink
    I(-1.1f, 2.1f, -17.42f, 2.8f, 0.8f, 0.35f, woodC);                        // upar ki almari
    IP(1.0f, -17.2f, 0.8f, 1.9f, 0.8f, steel);                                // fridge

    // ---- Dining ----
    IP(-2.5f, -12.5f, 1.6f, 0.75f, 0.9f, woodC);
    IP(-3.55f, -12.5f, 0.45f, 0.9f, 0.45f, wood2);
    IP(-1.45f, -12.5f, 0.45f, 0.9f, 0.45f, wood2);
    IP(-2.5f, -13.5f, 0.45f, 0.9f, 0.45f, wood2);
    IP(-2.5f, -11.5f, 0.45f, 0.9f, 0.45f, wood2);

    // ---- Bedroom (peeche, baayein kone me) ----
    IP(-8.3f, -16.3f, 2.0f, 0.5f, 2.3f, woodC);                               // bed
    I(-8.3f, 0.61f, -16.3f, 1.9f, 0.22f, 2.2f, bedC);                         // gadda
    I(-8.3f, 0.75f, -15.8f, 1.92f, 0.08f, 1.4f, blueC);                       // chadar
    I(-8.3f, 0.81f, -17.1f, 1.3f, 0.14f, 0.5f, white);                        // takiya
    I(-8.3f, 0.93f, -17.45f, 2.1f, 0.9f, 0.12f, wood2);                       // headboard
    IP(-6.7f, -17.2f, 0.5f, 0.5f, 0.5f, woodC);                               // bedside table
    I(-6.7f, 0.68f, -17.2f, 0.2f, 0.3f, 0.2f, lampC);
    IP(-9.2f, -8.0f, 0.7f, 2.2f, 2.0f, wood2);                                // almari

    // ---- Desk aur computer (daayein deewar ke saath) ----
    IP(1.2f, -10.0f, 0.7f, 0.75f, 1.8f, woodC);
    I(1.45f, 1.1f, -10.0f, 0.05f, 0.45f, 0.7f, dark);
    I(1.4f, 0.85f, -10.0f, 0.12f, 0.15f, 0.12f, steel);
    IP(0.2f, -10.0f, 0.5f, 0.9f, 0.5f, Vec3(0.15f, 0.15f, 0.18f));

    // ---- Deewar ki tasveerein (peeche) ----
    I(-4.0f, 1.9f, -17.57f, 0.9f, 0.6f, 0.04f, Vec3(0.80f, 0.50f, 0.20f));
    I(-5.2f, 2.0f, -17.57f, 0.6f, 0.8f, 0.04f, Vec3(0.20f, 0.50f, 0.70f));

    places.push_back({"HOME", W(-3, 0, -3.5f), 4.0f});
}

void placeStyle(const char* name, char& icon, Vec3& color) {
    icon = '?';
    color = Vec3(1.0f, 1.0f, 1.0f);
    if (!std::strcmp(name, "POLICE STATION"))      { icon = 'P'; color = Vec3(0.25f, 0.50f, 1.00f); }
    else if (!std::strcmp(name, "HOSPITAL"))       { icon = 'H'; color = Vec3(1.00f, 0.25f, 0.25f); }
    else if (!std::strcmp(name, "CAR STORE"))      { icon = 'C'; color = Vec3(1.00f, 0.60f, 0.15f); }
    else if (!std::strcmp(name, "HEALTH & SUPPLY")){ icon = '+'; color = Vec3(0.25f, 0.85f, 0.45f); }
    else if (!std::strcmp(name, "GUN STORE"))      { icon = 'G'; color = Vec3(1.00f, 0.85f, 0.20f); }
    else if (!std::strcmp(name, "HOME"))           { icon = 'M'; color = Vec3(0.95f, 0.55f, 1.00f); }
}

PlaceMenu placeMenu(const char* name) {
    if (!std::strcmp(name, "POLICE STATION"))
        return {"Police Station. Wanted level and police missions will be here. Coming soon.", "", "", "", ""};
    if (!std::strcmp(name, "HOSPITAL"))
        return {"Hospital. Heal and recover here. Coming soon.", "", "", "", ""};
    if (!std::strcmp(name, "CAR STORE"))
        return {"Car Store. Pick a car and buy it. It will be parked outside.",
                "NEXT", "Show next car", "BUY", "Buy the selected car"};
    if (!std::strcmp(name, "HEALTH & SUPPLY"))
        return {"Health and Supply. Buy medicine and supplies here. Coming soon.", "", "", "", ""};
    if (!std::strcmp(name, "GUN STORE"))
        return {"Gun Store. Weapons shop. Coming soon.", "", "", "", ""};
    return {"Coming soon.", "", "", "", ""};
}



