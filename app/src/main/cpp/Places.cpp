#include "Places.h"
#include <cstdint>
#include <cstring>

extern const uint8_t kFont[95][5];      // UI.cpp ka 5x7 font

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
        for (int sx = -1; sx <= 1; sx += 2)
            for (int sz = -1; sz <= 1; sz += 2)
                b.addBox(W(x + 0.95f * sx, 0.35f, z + 1.3f * sz), Vec3(0.28f, 0.70f, 0.70f),
                         Vec3(0.08f, 0.08f, 0.09f));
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