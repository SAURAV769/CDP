#pragma once
#include <string>
#include <vector>
#include "Math.h"
#include "Mesh.h"
#include "Shader.h"

class Story {
public:
    // Main har frame ye bharta hai
    struct Context {
        Vec3 focusPos;               // gaadi me ho to gaadi ki, warna player ki jagah
        int drivingCar = -1;         // -1 = paidal
        bool actionPressed = false;  // cutscene me line skip karne ke liye
        const Vec3* carPos = nullptr;
        int carCount = 0;
    };

    void init();                     // CPU: kahani ka data + marker meshes
    void update(float dt, const Context& ctx);

    // Sabse last me draw karo (marker fog ke bina door se dikhta hai)
    void drawMarker(ShaderLib& shaders, const Mat4& viewProj, int contextGeneration);

    // ---- Main ke liye ----
    bool inCutscene() const;                              // true = player/gaadi freeze
    bool cutsceneCamera(Vec3& eye, Vec3& focus) const;    // true = camera override karo
    bool takeRespawn(Vec3& pos);                          // fail hone par wapas bhejna

    // ---- UI (File 13) ke liye ----
    bool hasDialogue() const;
    const char* dialogueSpeaker() const;
    const char* dialogueText() const;
    const char* objective() const;
    const char* missionTitle() const;
    bool hasMarker() const;
    Vec3 markerPos() const;
    float markerDistance() const { return markerDist_; }
    bool timed() const;
    float timeLeft() const { return timeLeft_; }
    const char* banner() const { return banner_.c_str(); }
    float bannerTime() const { return bannerTimer_; }     // > 0 jab tak dikhana hai
    bool finished() const { return finished_; }
    
    // Save/load ke liye
    int missionIndex() const { return mission_; }
    int stepIndex() const { return step_; }
    void restore(int mission, int step);
    
    // UI ke bina timer dikhta nahi, isliye abhi band. File 13 ke baad true kar dena.
    bool timedChallenges = false;

private:
    enum StepType { STEP_DIALOGUE, STEP_ENTER_CAR, STEP_GOTO };
    enum Mode { MODE_ANY, MODE_FOOT, MODE_CAR };

    struct Line { const char* who; const char* text; };

    struct Step {
        StepType type = STEP_DIALOGUE;
        const char* objective = "";
        std::vector<Line> lines;       // dialogue
        bool cutscene = false;
        int car = -1;                  // enter-car (-1 = koi bhi)
        Vec3 target;                   // goto
        float radius = 6.0f;
        Mode mode = MODE_ANY;
        float timeLimit = 0.0f;
        bool checkpoint = false;
    };

    struct Mission {
        const char* title;
        std::vector<Step> steps;
    };

    static Step dlg(std::vector<Line> lines, bool cutscene);
    static Step enterCar(int car, const char* objective);
    static Step goTo(Vec3 target, float radius, Mode mode, const char* objective,
                     float timeLimit, bool checkpoint);

    const Step* cur() const;
    void beginStep(const Context& ctx);
    void completeStep();
    void showBanner(const std::string& text, float secs);

    std::vector<Mission> missions_;
    int mission_ = 0, step_ = 0;
    bool needBegin_ = true;
    bool finished_ = false;
    float time_ = 0;

    // dialogue
    int line_ = 0;
    float lineTimer_ = 0, lineElapsed_ = 0, cutsceneTime_ = 0;
    Vec3 anchor_;

    // goto
    float timeLeft_ = 0;
    Vec3 stepStart_;
    bool respawn_ = false;
    Vec3 respawnPos_;
    float markerDist_ = 0;

    std::vector<Vec3> carPos_;

    std::string banner_;
    float bannerTimer_ = 0;

    Mesh ringA_, pillarA_;   // goto marker (gulabi)
    Mesh ringB_, pillarB_;   // gaadi ka marker (cyan)
};