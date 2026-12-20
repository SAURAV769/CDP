#include "UI.h"
#include "World.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

// ---------------------------------------------------------------------------
// Shader
// ---------------------------------------------------------------------------

static const char* kVS = R"GLSL(#version 300 es
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec4 aColor;
uniform vec2 uScreen;
out vec4 vColor;
void main() {
    vec2 p = aPos / uScreen;
    gl_Position = vec4(p.x * 2.0 - 1.0, 1.0 - p.y * 2.0, 0.0, 1.0);
    vColor = aColor;
}
)GLSL";

static const char* kFS = R"GLSL(#version 300 es
precision mediump float;
in vec4 vColor;
out vec4 outColor;
void main() { outColor = vColor; }
)GLSL";

// ---------------------------------------------------------------------------
// 5x7 font, ASCII 32..126. Har glyph 5 columns, bit0 = upar ki row.
// ---------------------------------------------------------------------------

extern const uint8_t kFont[95][5];
const uint8_t kFont[95][5] = {
    {0x00,0x00,0x00,0x00,0x00}, {0x00,0x00,0x5F,0x00,0x00}, {0x00,0x07,0x00,0x07,0x00},
    {0x14,0x7F,0x14,0x7F,0x14}, {0x24,0x2A,0x7F,0x2A,0x12}, {0x23,0x13,0x08,0x64,0x62},
    {0x36,0x49,0x56,0x20,0x50}, {0x00,0x05,0x03,0x00,0x00}, {0x00,0x1C,0x22,0x41,0x00},
    {0x00,0x41,0x22,0x1C,0x00}, {0x14,0x08,0x3E,0x08,0x14}, {0x08,0x08,0x3E,0x08,0x08},
    {0x00,0x50,0x30,0x00,0x00}, {0x08,0x08,0x08,0x08,0x08}, {0x00,0x60,0x60,0x00,0x00},
    {0x20,0x10,0x08,0x04,0x02}, {0x3E,0x51,0x49,0x45,0x3E}, {0x00,0x42,0x7F,0x40,0x00},
    {0x42,0x61,0x51,0x49,0x46}, {0x21,0x41,0x45,0x4B,0x31}, {0x18,0x14,0x12,0x7F,0x10},
    {0x27,0x45,0x45,0x45,0x39}, {0x3C,0x4A,0x49,0x49,0x30}, {0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36}, {0x06,0x49,0x49,0x29,0x1E}, {0x00,0x36,0x36,0x00,0x00},
    {0x00,0x56,0x36,0x00,0x00}, {0x08,0x14,0x22,0x41,0x00}, {0x14,0x14,0x14,0x14,0x14},
    {0x00,0x41,0x22,0x14,0x08}, {0x02,0x01,0x51,0x09,0x06}, {0x32,0x49,0x79,0x41,0x3E},
    {0x7E,0x11,0x11,0x11,0x7E}, {0x7F,0x49,0x49,0x49,0x36}, {0x3E,0x41,0x41,0x41,0x22},
    {0x7F,0x41,0x41,0x22,0x1C}, {0x7F,0x49,0x49,0x49,0x41}, {0x7F,0x09,0x09,0x09,0x01},
    {0x3E,0x41,0x49,0x49,0x7A}, {0x7F,0x08,0x08,0x08,0x7F}, {0x00,0x41,0x7F,0x41,0x00},
    {0x20,0x40,0x41,0x3F,0x01}, {0x7F,0x08,0x14,0x22,0x41}, {0x7F,0x40,0x40,0x40,0x40},
    {0x7F,0x02,0x0C,0x02,0x7F}, {0x7F,0x04,0x08,0x10,0x7F}, {0x3E,0x41,0x41,0x41,0x3E},
    {0x7F,0x09,0x09,0x09,0x06}, {0x3E,0x41,0x51,0x21,0x5E}, {0x7F,0x09,0x19,0x29,0x46},
    {0x46,0x49,0x49,0x49,0x31}, {0x01,0x01,0x7F,0x01,0x01}, {0x3F,0x40,0x40,0x40,0x3F},
    {0x1F,0x20,0x40,0x20,0x1F}, {0x3F,0x40,0x38,0x40,0x3F}, {0x63,0x14,0x08,0x14,0x63},
    {0x07,0x08,0x70,0x08,0x07}, {0x61,0x51,0x49,0x45,0x43}, {0x00,0x7F,0x41,0x41,0x00},
    {0x02,0x04,0x08,0x10,0x20}, {0x00,0x41,0x41,0x7F,0x00}, {0x04,0x02,0x01,0x02,0x04},
    {0x40,0x40,0x40,0x40,0x40}, {0x00,0x01,0x02,0x04,0x00}, {0x20,0x54,0x54,0x54,0x78},
    {0x7F,0x48,0x44,0x44,0x38}, {0x38,0x44,0x44,0x44,0x20}, {0x38,0x44,0x44,0x48,0x7F},
    {0x38,0x54,0x54,0x54,0x18}, {0x08,0x7E,0x09,0x01,0x02}, {0x0C,0x52,0x52,0x52,0x3E},
    {0x7F,0x08,0x04,0x04,0x78}, {0x00,0x44,0x7D,0x40,0x00}, {0x20,0x40,0x44,0x3D,0x00},
    {0x7F,0x10,0x28,0x44,0x00}, {0x00,0x41,0x7F,0x40,0x00}, {0x7C,0x04,0x18,0x04,0x78},
    {0x7C,0x08,0x04,0x04,0x78}, {0x38,0x44,0x44,0x44,0x38}, {0x7C,0x14,0x14,0x14,0x08},
    {0x08,0x14,0x14,0x18,0x7C}, {0x7C,0x08,0x04,0x04,0x08}, {0x48,0x54,0x54,0x54,0x20},
    {0x04,0x3F,0x44,0x40,0x20}, {0x3C,0x40,0x40,0x20,0x7C}, {0x1C,0x20,0x40,0x20,0x1C},
    {0x3C,0x40,0x30,0x40,0x3C}, {0x44,0x28,0x10,0x28,0x44}, {0x0C,0x50,0x50,0x50,0x3C},
    {0x44,0x64,0x54,0x4C,0x44}, {0x00,0x08,0x36,0x41,0x00}, {0x00,0x00,0x7F,0x00,0x00},
    {0x00,0x41,0x36,0x08,0x00}, {0x10,0x08,0x08,0x10,0x08},
};

// ---------------------------------------------------------------------------
// GL setup
// ---------------------------------------------------------------------------

bool UI::ensure(int gen) {
    if (gen == gen_) return ok_;
    gen_ = gen;
    sh_.reset();
    vao_ = vbo_ = 0;

    ok_ = sh_.build(kVS, kFS);
    if (!ok_) return false;

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(2 * sizeof(float)));
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    locScreen_ = glGetUniformLocation(sh_.id(), "uScreen");
    verts_.reserve(6 * 6 * 4000);
    return true;
}

void UI::begin() {
    sh_.use();
    glUniform2f(locScreen_, W_, H_);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void UI::flush() {
    if (verts_.empty()) return;
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(verts_.size() * sizeof(float)),
                 verts_.data(), GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, (GLsizei)(verts_.size() / 6));
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    verts_.clear();
}

void UI::end() {
    flush();
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);     // 3D ke liye wapas
    glEnable(GL_CULL_FACE);
}

// ---------------------------------------------------------------------------
// Shapes
// ---------------------------------------------------------------------------

static void pushV(std::vector<float>& v, float x, float y, UI* /*unused*/, float r, float g, float b, float a) {
    v.push_back(x); v.push_back(y);
    v.push_back(r); v.push_back(g); v.push_back(b); v.push_back(a);
}

void UI::tri(P a, P b, P c, Col col) {
    pushV(verts_, a.x, a.y, nullptr, col.r, col.g, col.b, col.a);
    pushV(verts_, b.x, b.y, nullptr, col.r, col.g, col.b, col.a);
    pushV(verts_, c.x, c.y, nullptr, col.r, col.g, col.b, col.a);
}

void UI::quad(P a, P b, P c, P d, Col col) {
    tri(a, b, c, col);
    tri(a, c, d, col);
}

void UI::rect(float x, float y, float w, float h, Col c) {
    quad({x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}, c);
}

void UI::circle(float cx, float cy, float r, Col c) {
    const int seg = 28;
    for (int i = 0; i < seg; i++) {
        float a0 = i * 6.2831853f / seg, a1 = (i + 1) * 6.2831853f / seg;
        tri({cx, cy}, {cx + r * std::cos(a0), cy + r * std::sin(a0)},
            {cx + r * std::cos(a1), cy + r * std::sin(a1)}, c);
    }
}

void UI::ring(float cx, float cy, float r0, float r1, Col c) {
    const int seg = 32;
    for (int i = 0; i < seg; i++) {
        float a0 = i * 6.2831853f / seg, a1 = (i + 1) * 6.2831853f / seg;
        P p0 = {cx + r0 * std::cos(a0), cy + r0 * std::sin(a0)};
        P p1 = {cx + r1 * std::cos(a0), cy + r1 * std::sin(a0)};
        P p2 = {cx + r1 * std::cos(a1), cy + r1 * std::sin(a1)};
        P p3 = {cx + r0 * std::cos(a1), cy + r0 * std::sin(a1)};
        quad(p0, p1, p2, p3, c);
    }
}

// ---------------------------------------------------------------------------
// Text
// ---------------------------------------------------------------------------

float UI::textW(const std::string& s, int scale) const {
    return s.empty() ? 0.0f : (float)(s.size() * 6 * scale - scale);
}

void UI::text(float x, float y, const std::string& s, int scale, Col c) {
    float sc = (float)scale;
    for (unsigned char ch : s) {
        if (ch < 32 || ch > 126) ch = '?';
        const uint8_t* g = kFont[ch - 32];
        for (int col = 0; col < 5; col++) {
            uint8_t bits = g[col];
            int row = 0;
            while (row < 7) {
                if (bits & (1 << row)) {
                    int start = row;
                    while (row < 7 && (bits & (1 << row))) row++;
                    rect(x + col * sc, y + start * sc, sc, (row - start) * sc, c);
                } else {
                    row++;
                }
            }
        }
        x += 6.0f * sc;
    }
}

void UI::textShadow(float x, float y, const std::string& s, int scale, Col c) {
    text(x + scale, y + scale, s, scale, {0, 0, 0, c.a * 0.7f});
    text(x, y, s, scale, c);
}

static std::vector<std::string> wrapText(const char* text, int maxChars) {
    if (maxChars < 8) maxChars = 8;
    std::vector<std::string> lines;
    std::string cur, word;
    for (const char* p = text;; ++p) {
        if (*p == ' ' || *p == 0) {
            if (!word.empty()) {
                if (cur.empty()) cur = word;
                else if ((int)(cur.size() + 1 + word.size()) <= maxChars) cur += " " + word;
                else { lines.push_back(cur); cur = word; }
                word.clear();
            }
            if (*p == 0) break;
        } else {
            word.push_back(*p);
        }
    }
    if (!cur.empty()) lines.push_back(cur);
    return lines;
}

static bool sameStr(const char* a, const char* b) { return std::strcmp(a, b) == 0; }

static void speakerColor(const char* who, float& r, float& g, float& b) {
    if (sameStr(who, "LUNA"))       { r = 1.0f; g = 0.45f; b = 0.85f; }
    else if (sameStr(who, "RAFA"))  { r = 1.0f; g = 0.82f; b = 0.25f; }
    else if (sameStr(who, "MARCO")) { r = 0.4f; g = 0.90f; b = 1.0f; }
    else                            { r = 1.0f; g = 1.0f;  b = 1.0f; }
}

// ---------------------------------------------------------------------------
// Minimap (camera ke saath ghoomta hai; upar = jis taraf camera dekh raha hai)
// ---------------------------------------------------------------------------

void UI::drawMinimap(const Story& story, const Hud& hud) {
    const float h = H_, w = W_;
    const float size = 0.30f * h;
    const float mx0 = w - size - 0.025f * h;
    const float my0 = 0.025f * h;
    const float cx = mx0 + size * 0.5f, cy = my0 + size * 0.5f;
    const float range = 75.0f;                       // player se kitne meter tak dikhe
    const float sc = (size * 0.5f) / range;

    const float cs = std::cos(hud.camYaw), sn = std::sin(hud.camYaw);
    auto tm = [&](float wx, float wz) -> P {
        float dx = wx - hud.pos.x, dz = wz - hud.pos.z;
        float u = dx * cs + dz * (-sn);              // camera ke daayein
        float v = dx * (-sn) + dz * (-cs);           // camera ke aage
        return {cx + u * sc, cy - v * sc};
    };
    auto worldRect = [&](float x0, float z0, float x1, float z1, Col c) {
        quad(tm(x0, z0), tm(x1, z0), tm(x1, z1), tm(x0, z1), c);
    };

    // Scissor: map ke bahar kuch na dikhe
    flush();
    glEnable(GL_SCISSOR_TEST);
    glScissor((GLint)mx0, (GLint)(h - (my0 + size)), (GLsizei)size, (GLsizei)size);

        rect(mx0, my0, size, size, {0.35f, 0.30f, 0.22f, 0.95f});                       // bahar ki zameen
    const float land = World::kLandHalf;
    worldRect(-land, -land, land, land, {0.80f, 0.72f, 0.52f, 1.0f});               // ret ki patti
    worldRect(-(land - 75.0f), -(land - 75.0f), land - 75.0f, land - 75.0f,
              {0.28f, 0.55f, 0.30f, 1.0f});                                         // ghaas
    const float half = World::kHalf;
    worldRect(-half, -half, half, half, {0.20f, 0.22f, 0.28f, 1.0f});               // shehar
    
    
    const int N = World::kBlocks;
    const float R2 = World::kRoad * 0.5f;
    for (int k = 0; k <= N; k++) {
        float line = (k - N * 0.5f) * World::kPitch;
        worldRect(line - R2, -half, line + R2, half, {0.46f, 0.47f, 0.56f, 1.0f});
        worldRect(-half, line - R2, half, line + R2, {0.46f, 0.47f, 0.56f, 1.0f});
    }
    
    // Jagahon ke nishan (police, hospital, ...)
    if (hud.places) {
        const float padP = 0.025f * h;
        const int ts = std::max(1, S_ - 1);
        for (const Place& pl : *hud.places) {
            P p = tm(pl.pos.x, pl.pos.z);
            bool clamped = false;
            if (p.x < mx0 + padP) { p.x = mx0 + padP; clamped = true; }
            if (p.x > mx0 + size - padP) { p.x = mx0 + size - padP; clamped = true; }
            if (p.y < my0 + padP) { p.y = my0 + padP; clamped = true; }
            if (p.y > my0 + size - padP) { p.y = my0 + size - padP; clamped = true; }

            char icon;
            Vec3 pc;
            placeStyle(pl.name, icon, pc);
            float sz = 0.016f * h;
            float a = clamped ? 0.65f : 1.0f;
            rect(p.x - sz - 2, p.y - sz - 2, 2 * sz + 4, 2 * sz + 4, {1, 1, 1, a});
            rect(p.x - sz, p.y - sz, 2 * sz, 2 * sz, {pc.x, pc.y, pc.z, a});
            char s[2] = {icon, 0};
            text(p.x - 2.5f * ts, p.y - 3.5f * ts, s, ts, {0, 0, 0, a});
        }
    }
    
    // Objective ka nishan (bahar ho to kinare par chipka)
    if (story.hasMarker()) {
        Vec3 mp = story.markerPos();
        P p = tm(mp.x, mp.z);
        float pad = 0.02f * h;
        bool clamped = false;
        if (p.x < mx0 + pad) { p.x = mx0 + pad; clamped = true; }
        if (p.x > mx0 + size - pad) { p.x = mx0 + size - pad; clamped = true; }
        if (p.y < my0 + pad) { p.y = my0 + pad; clamped = true; }
        if (p.y > my0 + size - pad) { p.y = my0 + size - pad; clamped = true; }
        circle(p.x, p.y, (clamped ? 0.012f : 0.018f) * h, {1.0f, 0.35f, 0.75f, 1.0f});
        circle(p.x, p.y, (clamped ? 0.006f : 0.009f) * h, {1.0f, 1.0f, 1.0f, 1.0f});
    }
    flush();
    glDisable(GL_SCISSOR_TEST);

    // Border + player ka teer
    const float b = 0.003f * h;
    Col bc = {1, 1, 1, 0.8f};
    rect(mx0 - b, my0 - b, size + 2 * b, b, bc);
    rect(mx0 - b, my0 + size, size + 2 * b, b, bc);
    rect(mx0 - b, my0, b, size, bc);
    rect(mx0 + size, my0, b, size, bc);
    tri({cx, cy - 0.022f * h}, {cx - 0.013f * h, cy + 0.016f * h}, {cx + 0.013f * h, cy + 0.016f * h},
        {1.0f, 0.9f, 0.2f, 1.0f});

    // Ghadi (map ke neeche)
    int hh = (int)hud.hours % 24;
    int mm = (int)((hud.hours - std::floor(hud.hours)) * 60.0f);
    char clk[16];
    std::snprintf(clk, sizeof(clk), "%02d:%02d", hh, mm);
    std::string cs2 = clk;
    textShadow(mx0 + size - textW(cs2, S_), my0 + size + 0.012f * h, cs2, S_, {1, 1, 1, 0.9f});
    std::string cashS = "$" + std::to_string(hud.cash);
    textShadow(mx0 + size - textW(cashS, S_), my0 + size + 0.012f * h + 10.0f * S_, cashS, S_,
               {0.4f, 1.0f, 0.5f, 0.95f});
}

// ---------------------------------------------------------------------------
// Touch controls
// ---------------------------------------------------------------------------

void UI::drawControls(const Input& in, const Hud& hud, bool cutscene) {
    const float w = W_, h = H_;
    const int ih = (int)h, iw = (int)w;

    if (!cutscene) {
        // Joystick (touch hote hi wahin banta hai; warna halka sanket)
        float R = Input::joyRadius(ih);
        if (in.joystickActive()) {
            circle(in.joyBaseX(), in.joyBaseY(), R, {1, 1, 1, 0.10f});
            ring(in.joyBaseX(), in.joyBaseY(), R * 0.96f, R, {1, 1, 1, 0.45f});
            circle(in.joyKnobX(), in.joyKnobY(), R * 0.42f, {1, 1, 1, 0.45f});
        } else {
            float hx = 0.26f * h, hy = 0.74f * h;
            ring(hx, hy, R * 0.96f, R, {1, 1, 1, 0.22f});
            circle(hx, hy, R * 0.42f, {1, 1, 1, 0.10f});
        }
    }

    for (int i = 0; i < BTN_COUNT; i++) {
        Btn b = (Btn)i;
        if (cutscene && b != BTN_ACTION) continue;

        float bx = Input::buttonX(b, iw, ih);
        float by = Input::buttonY(b, iw, ih);
        float br = Input::buttonRadius(b, ih);

        const char* label = "";
        if (hud.placeOpen >= 0 && hud.places && hud.placeOpen < (int)hud.places->size()) {
            PlaceMenu pm = placeMenu((*hud.places)[hud.placeOpen].name);
            label = (b == BTN_ACTION) ? "CLOSE" : (b == BTN_JUMP ? pm.labelA : pm.labelB);
            if (!label[0]) continue;                    // is jagah par ye button kaam nahi karta
        } else if (cutscene) {
            label = "SKIP";
        } else if (b == BTN_ACTION) {
            label = hud.driving ? "EXIT" : ((hud.nearCar || hud.placeNear >= 0) ? "ENTER" : "USE");
        } else if (b == BTN_JUMP) {
            label = hud.driving ? "BRAKE" : "JUMP";
        } else {
            label = hud.driving ? "BOOST" : "RUN";
        }
        bool lit = in.down(b) || (b == BTN_ACTION && (hud.nearCar || hud.placeNear >= 0) && !hud.driving && !cutscene);
        circle(bx, by, br, {1, 1, 1, in.down(b) ? 0.40f : 0.14f});
        ring(bx, by, br * 0.93f, br, lit ? Col{1.0f, 0.85f, 0.3f, 0.95f} : Col{1, 1, 1, 0.5f});

        std::string l = label;
        text(bx - textW(l, S_) * 0.5f, by - 3.5f * S_, l, S_, {1, 1, 1, 0.95f});
    }
}

// ---------------------------------------------------------------------------
// Dialogue (cutscene = letterbox + neeche text, warna upar chhota box)
// ---------------------------------------------------------------------------

void UI::drawDialogue(const Story& story, bool cutscene) {
    if (!story.hasDialogue()) return;
    const float w = W_, h = H_;
    const char* who = story.dialogueSpeaker();
    float cr, cg, cb;
    speakerColor(who, cr, cg, cb);
    Col nameCol = {cr, cg, cb, 1.0f};

    if (cutscene) {
        float topBar = 0.10f * h, botBar = 0.20f * h;
        rect(0, 0, w, topBar, {0, 0, 0, 1});
        rect(0, h - botBar, w, botBar, {0, 0, 0, 1});

        float pad = 0.05f * w;
        int maxChars = (int)((w - 2 * pad) / (6.0f * S_));
        auto lines = wrapText(story.dialogueText(), maxChars);
        float y = h - botBar + 0.02f * h;
        text(pad, y, who, S_, nameCol);
        y += 11.0f * S_;
        for (auto& ln : lines) {
            text(pad, y, ln, S_, {1, 1, 1, 1});
            y += 10.0f * S_;
        }
    } else {
        float bw = 0.40f * w;
        float bx = (w - bw) * 0.5f;
        float by = 0.025f * h;
        float pad = 0.012f * h;
        int maxChars = (int)((bw - 2 * pad) / (6.0f * S_));
        auto lines = wrapText(story.dialogueText(), maxChars);
        float bh = pad * 2 + (11.0f + 10.0f * (float)lines.size()) * S_;
        rect(bx, by, bw, bh, {0, 0, 0, 0.62f});
        rect(bx, by, 0.004f * h, bh, {cr, cg, cb, 1.0f});
        float y = by + pad;
        text(bx + pad, y, who, S_, nameCol);
        y += 11.0f * S_;
        for (auto& ln : lines) {
            text(bx + pad, y, ln, S_, {1, 1, 1, 1});
            y += 10.0f * S_;
        }
    }
}

void UI::drawPlacePanel(const Hud& hud) {
    if (!hud.places || hud.placeOpen < 0 || hud.placeOpen >= (int)hud.places->size()) return;
    const Place& pl = (*hud.places)[hud.placeOpen];
    char icon;
    Vec3 pc;
    placeStyle(pl.name, icon, pc);
    PlaceMenu pm = placeMenu(pl.name);

    rect(0, 0, W_, H_, {0, 0, 0, 0.45f});                        // peeche andhera
    float pw = 0.56f * W_;
    float ph = (sameStr(pl.name, "CAR STORE") ? 0.62f : 0.46f) * H_;
    float px = (W_ - pw) * 0.5f, py = (H_ - ph) * 0.5f;
    rect(px, py, pw, ph, {0.05f, 0.06f, 0.09f, 0.94f});
    rect(px, py, pw, 0.012f * H_, {pc.x, pc.y, pc.z, 1.0f});

    float pad = 0.03f * H_;
    int ts = S_ + 1;
    float y = py + pad + 0.012f * H_;
    textShadow(px + pad, y, pl.name, ts, {pc.x, pc.y, pc.z, 1.0f});
    y += 14.0f * ts;

    auto lines = wrapText(pm.descr, (int)((pw - 2 * pad) / (6.0f * S_)));
    for (auto& ln : lines) {
        text(px + pad, y, ln, S_, {1, 1, 1, 1});
        y += 10.0f * S_;
    }
    y += 8.0f * S_;

    // Vikalp (buttons par bhi yahi naam dikhte hain)
    if (pm.labelA[0]) {
        text(px + pad, y, std::string("[") + pm.labelA + "]  " + pm.descA, S_, {0.6f, 0.95f, 1.0f, 1.0f});
        y += 11.0f * S_;
    }
    if (pm.labelB[0]) {
        text(px + pad, y, std::string("[") + pm.labelB + "]  " + pm.descB, S_, {0.6f, 0.95f, 1.0f, 1.0f});
        y += 11.0f * S_;
    }

    if (sameStr(pl.name, "CAR STORE")) {
        y += 4.0f * S_;
        std::string nm = std::string("CAR ") + std::to_string(hud.shopSel + 1) + "/3:  " + hud.shopName +
                         "   $" + std::to_string(hud.shopPrice);
        textShadow(px + pad, y, nm, S_ + 1, {1.0f, 0.85f, 0.30f, 1.0f});
        y += 12.0f * (S_ + 1);

        float bx = px + pad + 36.0f * S_;
        float bw2 = 0.22f * pw;
        float bh2 = 5.0f * S_;
        auto statBar = [&](const char* label, float v) {
            text(px + pad, y, label, S_, {1, 1, 1, 1});
            rect(bx - 2, y - 2, bw2 + 4, bh2 + 4, {0, 0, 0, 0.6f});
            rect(bx, y, bw2 * std::max(0.05f, std::min(1.0f, v)), bh2, {0.4f, 0.8f, 1.0f, 1.0f});
            y += 9.0f * S_;
        };
        statBar("SPEED", hud.shopSpeed);
        statBar("ACCEL", hud.shopAccel);

        std::string cs = "YOUR CASH: $" + std::to_string(hud.cash) + (hud.shopOwned ? "     (OWNED)" : "");
        text(px + pad, y + 2.0f * S_, cs, S_, {0.4f, 1.0f, 0.5f, 1.0f});
    }
    if (hud.shopMsg && hud.shopMsg[0]) {
        text(px + pad, py + ph - pad - 7.0f * S_, hud.shopMsg, S_, {1.0f, 0.90f, 0.40f, 1.0f});
    }

    std::string hint = "ACTION: CLOSE";
    text(px + pw - pad - textW(hint, S_), py + ph - pad - 7.0f * S_, hint, S_, {1.0f, 0.85f, 0.3f, 1.0f});
}

// ---------------------------------------------------------------------------
// Objective, timer, banner, speed
// ---------------------------------------------------------------------------

void UI::drawPanels(const Story& story, const Hud& hud) {
    const float w = W_, h = H_;

    // Objective panel (upar-left)
    const char* obj = story.objective();
    if (obj[0]) {
        float pad = 0.012f * h;
        float pw = 0.27f * w;
        int maxChars = (int)((pw - 2 * pad) / (6.0f * S_));
        auto lines = wrapText(obj, maxChars);
        bool showDist = story.hasMarker();
        float rows = 11.0f + 10.0f * (float)lines.size() + (showDist ? 11.0f : 0.0f);
        float ph = pad * 2 + rows * S_;
        float px = 0.025f * h, py = 0.025f * h;
        rect(px, py, pw, ph, {0, 0, 0, 0.55f});
        rect(px, py, 0.004f * h, ph, {1.0f, 0.82f, 0.2f, 1.0f});

        float y = py + pad;
        text(px + pad, y, story.missionTitle(), S_, {1.0f, 0.82f, 0.2f, 1.0f});
        y += 11.0f * S_;
        for (auto& ln : lines) {
            text(px + pad, y, ln, S_, {1, 1, 1, 1});
            y += 10.0f * S_;
        }
        if (showDist) {
            char d[32];
            std::snprintf(d, sizeof(d), "%d M", (int)story.markerDistance());
            text(px + pad, y + S_, d, S_, {0.4f, 0.95f, 1.0f, 1.0f});
        }
    }

    // Timer (beech-upar)
    if (story.timed()) {
        int t = (int)std::ceil(story.timeLeft());
        char buf[16];
        std::snprintf(buf, sizeof(buf), "%d:%02d", t / 60, t % 60);
        std::string s = buf;
        bool urgent = story.timeLeft() < 10.0f;
        float blink = urgent ? (std::fmod(story.timeLeft(), 1.0f) < 0.5f ? 1.0f : 0.45f) : 1.0f;
        Col c = urgent ? Col{1.0f, 0.25f, 0.2f, blink} : Col{1, 1, 1, 1};
        int sc = S_ * 2;
        textShadow((w - textW(s, sc)) * 0.5f, 0.12f * h, s, sc, c);
    }

    // Banner (MISSION PASSED / FAILED / CHECKPOINT)
    if (story.bannerTime() > 0.0f) {
        std::string s = story.banner();
        float a = std::min(1.0f, story.bannerTime());
        int sc = S_ * 2;
        textShadow((w - textW(s, sc)) * 0.5f, 0.30f * h, s, sc, {1.0f, 0.85f, 0.25f, a});
    }

    // Speed (gaadi me)
    if (hud.driving) {
        char buf[24];
        std::snprintf(buf, sizeof(buf), "%d KM/H", (int)(hud.speedKmh + 0.5f));
        std::string s = buf;
        int sc = S_ + 1;
        textShadow((w - textW(s, sc)) * 0.5f, 0.90f * h, s, sc, {1, 1, 1, 0.95f});
    }
}

// ---------------------------------------------------------------------------
// Main draw
// ---------------------------------------------------------------------------

void UI::draw(const Renderer& r, const Input& in, const Story& story, const Hud& hud) {
    if (!ensure(r.contextGeneration())) return;
    W_ = (float)r.width();
    H_ = (float)r.height();
    if (W_ <= 0.0f || H_ <= 0.0f) return;
    S_ = std::max(2, (int)(H_ / 300.0f));

    bool cut = story.inCutscene();

    begin();
    if (hud.hurt > 0.01f) rect(0, 0, W_, H_, {0.80f, 0.05f, 0.05f, std::min(0.45f, hud.hurt * 0.35f)});
    if (!cut) drawMinimap(story, hud);
    drawControls(in, hud, cut);
    if (!cut) drawPanels(story, hud);
    drawDialogue(story, cut);
    if (!cut && hud.placeOpen < 0 && hud.placeNear >= 0 && hud.places &&
        hud.placeNear < (int)hud.places->size()) {
        std::string s = std::string("USE: ") + (*hud.places)[hud.placeNear].name;
        int sc = S_ + 1;
        textShadow((W_ - textW(s, sc)) * 0.5f, 0.78f * H_, s, sc, {1.0f, 0.95f, 0.6f, 1.0f});
    }
    if (hud.placeOpen >= 0) drawPlacePanel(hud);
    if (cut && story.bannerTime() > 0.0f) {
        std::string s = story.banner();
        int sc = S_ * 2;
        textShadow((W_ - textW(s, sc)) * 0.5f, 0.30f * H_, s, sc, {1.0f, 0.85f, 0.25f, std::min(1.0f, story.bannerTime())});
    }
    
    // DEBUG: coordinates (bug ki jagah batane ke liye). Hatana ho to showCoords = false ya ye block delete.
    if (showCoords) {
        char cb[64];
        std::snprintf(cb, sizeof(cb), "X %.1f  Z %.1f  Y %.1f", hud.pos.x, hud.pos.z, hud.pos.y);
        bool inCity = std::fabs(hud.pos.x) < World::kHalf && std::fabs(hud.pos.z) < World::kHalf;
        char zb[64];
        std::snprintf(zb, sizeof(zb), "%s  %02d:%02d", inCity ? "CITY" : "OUTSIDE",
                      (int)hud.hours % 24, (int)((hud.hours - std::floor(hud.hours)) * 60.0f));
        int cs = std::max(1, S_ - 1);
        float yb = H_ - 0.012f * H_ - 7.0f * cs;          // FPS wali line ka y
        textShadow(0.012f * H_, yb - 22.0f * cs, cb, cs, {1.0f, 1.0f, 1.0f, 0.95f});
        textShadow(0.012f * H_, yb - 11.0f * cs, zb, cs, {0.8f, 0.9f, 1.0f, 0.95f});
    }    
    
    
        // FPS (neeche-left, chhota)
    {
        char fb[24];
        std::snprintf(fb, sizeof(fb), "FPS %d", (int)(hud.fps + 0.5f));
        int fs = std::max(1, S_ - 1);
        Col fc = hud.fps >= 50.0f ? Col{0.4f, 1.0f, 0.4f, 0.95f}
               : hud.fps >= 30.0f ? Col{1.0f, 0.9f, 0.3f, 0.95f}
                                  : Col{1.0f, 0.3f, 0.25f, 0.95f};
        textShadow(0.012f * H_, H_ - 0.012f * H_ - 7.0f * fs, fb, fs, fc);
    }

    // Health bar (neeche-beech)
    {
        float bw = 0.26f * W_, bh = 0.014f * H_;
        float bx = (W_ - bw) * 0.5f + 0.02f * W_, by = 0.95f * H_;
        float f = std::max(0.0f, std::min(1.0f, hud.health / 100.0f));
        Col hc = f > 0.6f ? Col{0.30f, 0.90f, 0.40f, 0.95f}
               : (f > 0.3f ? Col{0.95f, 0.80f, 0.25f, 0.95f} : Col{0.95f, 0.25f, 0.20f, 0.95f});
        rect(bx - 3, by - 3, bw + 6, bh + 6, {0, 0, 0, 0.6f});
        rect(bx, by, bw * f, bh, hc);
        text(bx - textW("HP", S_) - 10.0f, by + bh * 0.5f - 3.5f * S_, "HP", S_, {1, 1, 1, 0.95f});
    }

    // Maut ki screen
    if (hud.dead) {
        float a = std::min(0.55f, hud.deadT * 0.5f);
        rect(0, 0, W_, H_, {0.35f, 0.0f, 0.0f, a});
        int sc = S_ * 4;
        float ta = std::min(1.0f, hud.deadT * 1.5f);
        std::string s = "YOU DIED";
        textShadow((W_ - textW(s, sc)) * 0.5f, 0.36f * H_, s, sc, {0.90f, 0.12f, 0.10f, ta});
    }
    if (hud.fade > 0.001f) rect(0, 0, W_, H_, {0, 0, 0, hud.fade});     // screen kaali
    end();
}