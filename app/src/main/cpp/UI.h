#pragma once
#include <string>
#include <vector>
#include <GLES3/gl3.h>
#include "Math.h"
#include "Shader.h"
#include "Renderer.h"
#include "Input.h"
#include "Story.h"
#include "Places.h"
#include "HpBar.h"

struct DbgLine { Vec3 a, b, c; };         // debug camera ki line (duniya ke coordinates, rang)

// Main har frame ye bharke deta hai
struct Hud {
    bool driving = false;
    bool nearCar = false;     // paidal hai aur gaadi paas hai
    float speedKmh = 0.0f;
    float hours = 12.0f;
    Vec3 pos;                 // player/gaadi ki jagah
    float camYaw = 0.0f;
    float fps = 0.0f;
    const std::vector<Place>* places = nullptr;
    int placeNear = -1;       // paidal player kis jagah ke darwaze par (-1 = koi nahi)
    int placeOpen = -1;       // kaunsi jagah ka panel khula hai (-1 = koi nahi)        
    float health = 250.0f;
    float maxHealth = 250.0f;
    float carHp = -1.0f;                      // gaadi chala rahe ho to 0 se 1, warna -1
    const std::vector<HpBar>* bars = nullptr;
    const Mat4* barVP = nullptr;
    float fovY = 1.05f;
    bool dead = false;
    float deadT = 0.0f;           // maut ke baad kitne second
    float hurt = 0.0f;            // chot lagne par laal chamak (1 se 0)
    float fade = 0.0f;            // 0 = saaf, 1 = kaali screen
    bool dbgOn = false;
    bool occOn = true;
    int dbgDrawn = 0, dbgFrustum = 0, dbgOccl = 0, dbgFar = 0;
    int dbgObjTested = 0, dbgObjOcc = 0;
    const std::vector<DbgLine>* dbgLines = nullptr;
    const Mat4* dbgVP = nullptr;
    int cash = 0;
    int wanted = 0;
    int shopSel = 0;                  // car store me kaun si gaadi chuni hai (0, 1, 2)
    const char* shopName = "";
    int shopPrice = 0;
    float shopSpeed = 0.0f;           // 0 se 1 (bar)
    float shopAccel = 0.0f;
    bool shopOwned = false;
    const char* shopMsg = "";         // "PURCHASED..." / "NOT ENOUGH CASH"
    
            
};

class UI {
public:
    // Sabse last me call karo (sab 3D draw hone ke baad)
    void draw(const Renderer& r, const Input& in, const Story& story, const Hud& hud);
    bool showCoords = true;    // DEBUG: coordinates dikhao (hatana ho to false)
    
private:
    struct Col { float r, g, b, a; };
    struct P { float x, y; };

    bool ensure(int generation);
    void begin();
    void end();
    void flush();

    // Shapes
    void rect(float x, float y, float w, float h, Col c);
    void tri(P a, P b, P c, Col col);
    void quad(P a, P b, P c, P d, Col col);
    void circle(float cx, float cy, float r, Col c);
    void ring(float cx, float cy, float r0, float r1, Col c);

    // Text (5x7 bitmap font)
    void text(float x, float y, const std::string& s, int scale, Col c);
    void textShadow(float x, float y, const std::string& s, int scale, Col c);
    float textW(const std::string& s, int scale) const;

    // Screens
    void drawMinimap(const Story& story, const Hud& hud);
    void drawControls(const Input& in, const Hud& hud, bool cutscene);
    void drawPanels(const Story& story, const Hud& hud);
    void drawDialogue(const Story& story, bool cutscene);
    void drawPlacePanel(const Hud& hud);
    void drawDebug(const Hud& hud);
    void drawDebugButtons(const Hud& hud);
    void hpBar(float x, float y, float w, float h, float frac, float alpha);
    void drawWorldBars(const Hud& hud);
    
    Shader sh_;
    GLuint vao_ = 0, vbo_ = 0;
    GLint locScreen_ = -1;
    int gen_ = -1;
    bool ok_ = false;

    std::vector<float> verts_;   // x, y, r, g, b, a
    float W_ = 0, H_ = 0;
    int S_ = 3;                  // text scale (screen ke hisaab se)
};