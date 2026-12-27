#pragma once
#include <android/input.h>

enum Btn { BTN_ACTION = 0, BTN_JUMP = 1, BTN_SPRINT = 2, BTN_LEFT = 3, BTN_RIGHT = 4,
           BTN_GAS = 5, BTN_BRAKE = 6, BTN_COUNT = 7 };

class Input {
public:
    // main.cpp se call hota hai
    bool handleEvent(AInputEvent* ev, int w, int h);
    void update(float dt);   // har frame ki shuruaat me, player se pehle

    // ---- Gameplay values ----
    float moveX() const { return moveX_; }   // -1 (left) .. +1 (right)
    float moveY() const { return moveY_; }   // -1 (back) .. +1 (forward)
    float lookX() const { return lookX_; }   // is frame ka swipe, screen-height ke fraction me
    float lookY() const { return lookY_; }   // (camera apni sensitivity se multiply karega)

    bool down(Btn b) const    { return down_[b]; }      // pakda hua hai
    bool pressed(Btn b) const { return pressed_[b]; }   // is frame me abhi dabaya

    // ---- UI drawing ke liye (pixels me) ----
    bool  joystickActive() const { return joyId_ >= 0; }
    float joyBaseX() const { return joyBaseX_; }
    float joyBaseY() const { return joyBaseY_; }
    float joyKnobX() const { return joyKnobX_; }
    float joyKnobY() const { return joyKnobY_; }
    static float joyRadius(int h) { return 0.16f * (float)h; }

    // drive = true ho to gaadi wale buttons (steering, gas, brake) ka layout
    static float buttonX(Btn b, int w, int h, bool drive = false);
    static float buttonY(Btn b, int w, int h, bool drive = false);
    static float buttonRadius(Btn b, int h, bool drive = false);
    static bool buttonActive(Btn b, bool drive) {
        if (drive && b == BTN_JUMP) return false;
        return drive || b <= BTN_SPRINT;
    }

    void setDriveMode(bool d);          // gaadi me baithe ho to true (joystick ki jagah buttons)

    // Debug buttons (top-left): DBG = debug camera, OCC = occlusion culling on/off
    static void debugButtonRect(int w, int h, float& x, float& y, float& bw, float& bh) {
        (void)w; x = 0.025f * h; y = 0.26f * h; bw = 0.12f * h; bh = 0.06f * h;
    }
    static void occButtonRect(int w, int h, float& x, float& y, float& bw, float& bh) {
        (void)w; x = 0.025f * h + 0.14f * h; y = 0.26f * h; bw = 0.12f * h; bh = 0.06f * h;
    }
    bool debugPressed() const { return dbgFlag_; }
    bool occPressed() const { return occFlag_; }

private:
    void pointerDown(int id, float x, float y);
    void pointerMove(int id, float x, float y);
    void pointerUp(int id);
    void releaseAll();
    void updateJoystick(float x, float y);

    int screenW_ = 0, screenH_ = 0;

    // joystick
    int   joyId_ = -1;
    float joyBaseX_ = 0, joyBaseY_ = 0, joyKnobX_ = 0, joyKnobY_ = 0;
    float moveX_ = 0, moveY_ = 0;

    // look
    int   lookId_ = -1;
    float lastLookX_ = 0, lastLookY_ = 0;
    float pendingLookX_ = 0, pendingLookY_ = 0;
    float lookX_ = 0, lookY_ = 0;

    // buttons
    int  btnId_[BTN_COUNT] = {-1, -1, -1, -1, -1, -1, -1};
    bool down_[BTN_COUNT] = {};
    bool pressed_[BTN_COUNT] = {};
    bool pendingPressed_[BTN_COUNT] = {};
    bool drive_ = false;
    bool pendingDbg_ = false, pendingOcc_ = false, dbgFlag_ = false, occFlag_ = false;
};