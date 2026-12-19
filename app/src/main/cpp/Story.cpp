#include "Story.h"
#include "Log.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <utility>

static const Vec3 kMagenta(2.5f, 0.5f, 1.6f);   // 1 se bada = chamakdaar (raat me bhi dikhe)
static const Vec3 kCyan(0.4f, 2.0f, 2.4f);

// ---------------------------------------------------------------------------
// Step banane ke helpers
// ---------------------------------------------------------------------------

Story::Step Story::dlg(std::vector<Line> lines, bool cutscene) {
    Step s;
    s.type = STEP_DIALOGUE;
    s.lines = std::move(lines);
    s.cutscene = cutscene;
    return s;
}

Story::Step Story::enterCar(int car, const char* objective) {
    Step s;
    s.type = STEP_ENTER_CAR;
    s.car = car;
    s.objective = objective;
    return s;
}

Story::Step Story::goTo(Vec3 target, float radius, Mode mode, const char* objective,
                        float timeLimit, bool checkpoint) {
    Step s;
    s.type = STEP_GOTO;
    s.target = target;
    s.radius = radius;
    s.mode = mode;
    s.objective = objective;
    s.timeLimit = timeLimit;
    s.checkpoint = checkpoint;
    return s;
}

// ---------------------------------------------------------------------------
// Kahani: "The Neon Job"
// Sadak ki lines x/z = -144, -96, -48, 0, 48, 96, 144
// ---------------------------------------------------------------------------

void Story::init() {
    missions_.clear();

    // ---- Mission 1: Wheels ----
    {
        Mission m;
        m.title = "Wheels";
        m.steps.push_back(dlg({
            {"LUNA", "Rafa, pick up. We have forty-eight hours to pull the Neon Job."},
            {"RAFA", "Forty-eight hours? Luna, I don't even have a car."},
            {"LUNA", "Red coupe, right there on the corner. Keys are in it. Don't scratch her."},
        }, true));
        m.steps.push_back(enterCar(0, "Get into the red car"));
        m.steps.push_back(goTo(Vec3(48, 0, 48), 7.0f, MODE_CAR, "Drive to Luna's garage", 0, true));
        m.steps.push_back(dlg({
            {"LUNA", "Nice driving. The garage is full of my gear, so keep moving."},
            {"RAFA", "Your garage, your problem."},
            {"LUNA", "Next stop, the harbor road. Vega's people are watching. Don't be late."},
        }, false));
        missions_.push_back(m);
    }

    // ---- Mission 2: Harbor Run ----
    {
        Mission m;
        m.title = "Harbor Run";
        m.steps.push_back(goTo(Vec3(-144, 0, -96), 8.0f, MODE_CAR,
                               "Reach the harbor road before time runs out", 80.0f, true));
        m.steps.push_back(dlg({
            {"MARCO", "You're late, kid. Are you the getaway or the funeral?"},
            {"RAFA", "Just talk, Marco."},
            {"MARCO", "The vault is under Crown Tower, downtown. Tonight."},
            {"LUNA", "Leave the car. Cameras read plates. Go on foot, Rafa."},
        }, true));
        missions_.push_back(m);
    }

    // ---- Mission 3: On Foot ----
    {
        Mission m;
        m.title = "On Foot";
        m.steps.push_back(goTo(Vec3(24, 0, 3), 4.0f, MODE_FOOT,
                               "Get out and walk to Crown Tower", 0, true));
        m.steps.push_back(dlg({
            {"LUNA", "Cameras go dark in sixty seconds. You're my eyes tonight."},
            {"RAFA", "I'm always your eyes."},
            {"LUNA", "Then stop talking and run!"},
        }, true));
        m.steps.push_back(goTo(Vec3(-48, 0, 24), 5.0f, MODE_FOOT,
                               "Run to the alley before the cameras return", 50.0f, true));
        m.steps.push_back(dlg({
            {"LUNA", "The vault is open. Do you have the case?"},
            {"RAFA", "Got it. Now we're the ones being hunted."},
            {"LUNA", "Then drive, Rafa. Drive like the city is on fire."},
        }, false));
        missions_.push_back(m);
    }

    // ---- Mission 4: The Getaway ----
    {
        Mission m;
        m.title = "The Getaway";
        m.steps.push_back(enterCar(-1, "Get into any car"));
        m.steps.push_back(goTo(Vec3(144, 0, 144), 8.0f, MODE_CAR,
                               "Reach the border road. Lose them!", 100.0f, true));
        m.steps.push_back(dlg({
            {"LUNA", "You made it. I can't believe you made it."},
            {"RAFA", "We made it. Together."},
            {"LUNA", "Vega won't stop. This was only the first job."},
        }, true));
        missions_.push_back(m);
    }

    // ---- Marker meshes (unit size; draw me scale hota hai) ----
    auto build = [](Vec3 col, Mesh& ring, Mesh& pillar) {
        MeshBuilder r;
        const int seg = 20;
        const float in = 0.88f, out = 1.0f;
        for (int i = 0; i < seg; i++) {
            float a0 = i * 6.2831853f / seg, a1 = (i + 1) * 6.2831853f / seg;
            Vec3 A(in * std::cos(a0), 0, in * std::sin(a0));
            Vec3 B(out * std::cos(a0), 0, out * std::sin(a0));
            Vec3 C(out * std::cos(a1), 0, out * std::sin(a1));
            Vec3 D(in * std::cos(a1), 0, in * std::sin(a1));
            r.addQuad(A, B, C, D, col);
            r.addQuad(D, C, B, A, col);      // dono winding: jo upar dikhe wahi bachta hai
        }
        ring.set(r);

        MeshBuilder p;
        p.addBox(Vec3(0, 30.0f, 0), Vec3(0.7f, 60.0f, 0.7f), col);
        p.addBox(Vec3(0, 1.0f, 0), Vec3(1.6f, 0.2f, 1.6f), col);
        pillar.set(p);
    };
    build(kMagenta, ringA_, pillarA_);
    build(kCyan, ringB_, pillarB_);

    mission_ = 0;
    step_ = 0;
    needBegin_ = true;
    finished_ = false;
}

// ---------------------------------------------------------------------------
// State
// ---------------------------------------------------------------------------

const Story::Step* Story::cur() const {
    if (finished_ || mission_ >= (int)missions_.size()) return nullptr;
    return &missions_[mission_].steps[step_];
}

static float dwell(const char* text) {
    float t = 2.2f + 0.05f * (float)std::strlen(text);
    return std::max(2.5f, std::min(8.0f, t));
}

void Story::showBanner(const std::string& text, float secs) {
    banner_ = text;
    bannerTimer_ = secs;
    LOGI("Banner: %s", text.c_str());
}

void Story::beginStep(const Context& ctx) {
    needBegin_ = false;
    const Step* st = cur();
    if (!st) return;

    if (st->type == STEP_DIALOGUE) {
        line_ = 0;
        lineElapsed_ = 0;
        cutsceneTime_ = 0;
        anchor_ = ctx.focusPos;
        lineTimer_ = dwell(st->lines[0].text);
        LOGI("%s: %s", st->lines[0].who, st->lines[0].text);
    } else {
        LOGI("Objective: %s", st->objective);
        if (st->type == STEP_GOTO) {
            stepStart_ = ctx.focusPos;
            timeLeft_ = (timedChallenges && st->timeLimit > 0.0f) ? st->timeLimit : 0.0f;
        }
    }
}

void Story::completeStep() {
    const Step* st = cur();
    bool cp = st && st->checkpoint;

    step_++;
    needBegin_ = true;

    if (step_ >= (int)missions_[mission_].steps.size()) {
        showBanner(std::string("MISSION PASSED: ") + missions_[mission_].title, 4.0f);
        mission_++;
        step_ = 0;
        if (mission_ >= (int)missions_.size()) {
            finished_ = true;
            showBanner("CHAPTER 1 COMPLETE", 6.0f);
        }
    } else if (cp) {
        showBanner("CHECKPOINT", 2.0f);
    }
}

void Story::update(float dt, const Context& ctx) {
    time_ += dt;
    if (bannerTimer_ > 0.0f) bannerTimer_ -= dt;

    carPos_.assign(ctx.carPos, ctx.carPos + (ctx.carPos ? ctx.carCount : 0));

    if (finished_) return;
    if (needBegin_) beginStep(ctx);
    const Step* st = cur();
    if (!st) return;

    switch (st->type) {
        case STEP_DIALOGUE: {
            cutsceneTime_ += dt;
            lineElapsed_ += dt;
            lineTimer_ -= dt;
            if (st->cutscene && ctx.actionPressed && lineElapsed_ > 0.4f) lineTimer_ = 0.0f;  // skip

            if (lineTimer_ <= 0.0f) {
                line_++;
                if (line_ >= (int)st->lines.size()) {
                    completeStep();
                } else {
                    lineTimer_ = dwell(st->lines[line_].text);
                    lineElapsed_ = 0.0f;
                    LOGI("%s: %s", st->lines[line_].who, st->lines[line_].text);
                }
            }
            break;
        }

        case STEP_ENTER_CAR: {
            bool in = (st->car < 0) ? (ctx.drivingCar >= 0) : (ctx.drivingCar == st->car);
            if (in) completeStep();
            break;
        }

        case STEP_GOTO: {
            bool modeOk = (st->mode == MODE_ANY) ||
                          (st->mode == MODE_FOOT && ctx.drivingCar < 0) ||
                          (st->mode == MODE_CAR && ctx.drivingCar >= 0);
            float dx = ctx.focusPos.x - st->target.x;
            float dz = ctx.focusPos.z - st->target.z;
            float d = std::sqrt(dx * dx + dz * dz);
            if (modeOk && d <= st->radius) {
                completeStep();
                break;
            }
            if (timedChallenges && st->timeLimit > 0.0f) {
                timeLeft_ -= dt;
                if (timeLeft_ <= 0.0f) {                 // time khatam: dobara koshish
                    showBanner("MISSION FAILED - TRY AGAIN", 3.0f);
                    timeLeft_ = st->timeLimit;
                    respawn_ = true;
                    respawnPos_ = stepStart_;
                }
            }
            break;
        }
    }

    if (hasMarker()) {
        Vec3 p = markerPos();
        float dx = ctx.focusPos.x - p.x, dz = ctx.focusPos.z - p.z;
        markerDist_ = std::sqrt(dx * dx + dz * dz);
    }
}

// ---------------------------------------------------------------------------
// Queries
// ---------------------------------------------------------------------------

bool Story::inCutscene() const {
    const Step* st = cur();
    return st && st->type == STEP_DIALOGUE && st->cutscene;
}

bool Story::cutsceneCamera(Vec3& eye, Vec3& focus) const {
    if (!inCutscene()) return false;
    float a = 0.9f + line_ * 1.9f + cutsceneTime_ * 0.3f;   // har line par naya "cut"
    float R = (line_ % 2 == 0) ? 7.5f : 5.5f;
    float H = 2.6f + 0.6f * (float)(line_ % 3);
    eye = anchor_ + Vec3(std::sin(a) * R, H, std::cos(a) * R);
    focus = anchor_ + Vec3(0.0f, 1.3f, 0.0f);
    return true;
}

bool Story::takeRespawn(Vec3& pos) {
    if (!respawn_) return false;
    respawn_ = false;
    pos = respawnPos_;
    return true;
}

bool Story::hasDialogue() const {
    const Step* st = cur();
    return st && st->type == STEP_DIALOGUE && line_ < (int)st->lines.size();
}

const char* Story::dialogueSpeaker() const {
    return hasDialogue() ? cur()->lines[line_].who : "";
}

const char* Story::dialogueText() const {
    return hasDialogue() ? cur()->lines[line_].text : "";
}

const char* Story::objective() const {
    const Step* st = cur();
    return (st && st->type != STEP_DIALOGUE) ? st->objective : "";
}

const char* Story::missionTitle() const {
    return (!finished_ && mission_ < (int)missions_.size()) ? missions_[mission_].title : "";
}

bool Story::hasMarker() const {
    const Step* st = cur();
    if (!st) return false;
    if (st->type == STEP_GOTO) return true;
    return st->type == STEP_ENTER_CAR && st->car >= 0 && st->car < (int)carPos_.size();
}

Vec3 Story::markerPos() const {
    const Step* st = cur();
    if (!st) return Vec3(0, 0, 0);
    if (st->type == STEP_GOTO) return st->target;
    if (st->type == STEP_ENTER_CAR && st->car >= 0 && st->car < (int)carPos_.size())
        return carPos_[st->car];
    return Vec3(0, 0, 0);
}

bool Story::timed() const {
    const Step* st = cur();
    return timedChallenges && st && st->type == STEP_GOTO && st->timeLimit > 0.0f;
}

// ---------------------------------------------------------------------------
// Marker draw
// ---------------------------------------------------------------------------

void Story::drawMarker(ShaderLib& sh, const Mat4& vp, int gen) {
    if (!hasMarker()) return;
    const Step* st = cur();
    bool isCar = (st->type == STEP_ENTER_CAR);

    Mesh& ring = isCar ? ringB_ : ringA_;
    Mesh& pillar = isCar ? pillarB_ : pillarA_;
    float radius = isCar ? 3.0f : st->radius;
    Vec3 p = markerPos();

    Shader& s = sh.world;
    s.use();
    // Fog hata do taaki door se bhi dikhe (frame ka last draw hai, World agle frame reset karta hai)
    s.setFloat("uFogStart", 2000.0f);
    s.setFloat("uFogEnd", 3000.0f);

    float pulse = 1.0f + 0.05f * std::sin(time_ * 4.0f);
    Mat4 m1 = Mat4::translate(Vec3(p.x, 0.08f, p.z))
            * Mat4::scale(Vec3(radius * pulse, 1.0f, radius * pulse));
    s.setMat4("uMVP", vp * m1);
    s.setMat4("uModel", m1);
    ring.draw(gen);

    Mat4 m2 = Mat4::translate(Vec3(p.x, 0.0f, p.z)) * Mat4::rotateY(time_ * 1.2f);
    s.setMat4("uMVP", vp * m2);
    s.setMat4("uModel", m2);
    pillar.draw(gen);
}

void Story::restore(int m, int s) {
    if (m < 0) m = 0;
    if (m >= (int)missions_.size()) {          // poora chapter pehle hi khatam
        mission_ = (int)missions_.size();
        finished_ = true;
        return;
    }
    mission_ = m;
    step_ = std::max(0, std::min(s, (int)missions_[m].steps.size() - 1));
    finished_ = false;
    needBegin_ = true;
}

