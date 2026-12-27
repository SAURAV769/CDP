#include "Input.h"
#include <cmath>

// ---------- Button layout (screen height ke hisab se, har phone par same feel) ----------
float Input::buttonX(Btn b, int w, int h, bool drive) {
    float u = (float)h;
    if (!drive) {
        switch (b) {
            case BTN_ACTION: return (float)w - 0.18f * u;
            case BTN_JUMP:   return (float)w - 0.40f * u;
            default:         return (float)w - 0.14f * u;   // SPRINT
        }
    }
    switch (b) {
        case BTN_ACTION: return 0.20f * u;                  // EXIT
        case BTN_JUMP:   return 0.35f * u;                  // DRIFT
        case BTN_SPRINT: return 0.20f * u;                  // BOOST
        case BTN_GAS:    return 0.35f * u;
        case BTN_BRAKE:  return 0.15f * u;
        case BTN_LEFT:   return (float)w - 0.36f * u;
        case BTN_RIGHT:  return (float)w - 0.14f * u;
    }
}

float Input::buttonY(Btn b, int w, int h, bool drive) {
    (void)w;
    float u = (float)h;
    if (!drive) {
        switch (b) {
            case BTN_ACTION: return u - 0.30f * u;
            case BTN_JUMP:   return u - 0.14f * u;
            default:         return u - 0.55f * u;          // SPRINT
        }
    }
    switch (b) {
        case BTN_ACTION: return u - 0.60f * u;              // EXIT
        case BTN_JUMP:   return u - 0.35f * u;              // DRIFT
        case BTN_SPRINT: return u - 0.85f * u;              // BOOST
        case BTN_GAS:    return u - 0.60f * u;              // GAS
        case BTN_BRAKE:  return u - 0.35f * u;              // BRAKE
        case BTN_LEFT:
        case BTN_RIGHT:  return u - 0.40f * u;              // LEFT, RIGHT
    }
}

float Input::buttonRadius(Btn b, int h, bool drive) {
    float u = (float)h;
    if (!drive) return (b == BTN_ACTION ? 0.10f : 0.08f) * u;
    switch (b) {
        case BTN_GAS:    return 0.12f * u;
        case BTN_BRAKE:  return 0.09f * u;
        case BTN_LEFT:
        case BTN_RIGHT:  return 0.10f * u;
        case BTN_JUMP:   return 0.075f * u;
        default:         return 0.07f * u;                  // ACTION, SPRINT
    }
}

void Input::setDriveMode(bool d) {
    if (d == drive_) return;
    drive_ = d;
    releaseAll();                       // mode badalte hi pakde hue sab touch chhod do
}

// ---------- Event handling ----------
bool Input::handleEvent(AInputEvent* ev, int w, int h) {
    if (AInputEvent_getType(ev) != AINPUT_EVENT_TYPE_MOTION) return false;
    screenW_ = w;
    screenH_ = h;

    int32_t action = AMotionEvent_getAction(ev);
    int32_t type = action & AMOTION_EVENT_ACTION_MASK;
    size_t idx = (action & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK)
                 >> AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;

    switch (type) {
        case AMOTION_EVENT_ACTION_DOWN:
        case AMOTION_EVENT_ACTION_POINTER_DOWN:
            pointerDown(AMotionEvent_getPointerId(ev, idx),
                        AMotionEvent_getX(ev, idx), AMotionEvent_getY(ev, idx));
            break;

        case AMOTION_EVENT_ACTION_MOVE: {
            size_t n = AMotionEvent_getPointerCount(ev);
            for (size_t i = 0; i < n; i++) {
                pointerMove(AMotionEvent_getPointerId(ev, i),
                            AMotionEvent_getX(ev, i), AMotionEvent_getY(ev, i));
            }
            break;
        }

        case AMOTION_EVENT_ACTION_UP:
        case AMOTION_EVENT_ACTION_POINTER_UP:
            pointerUp(AMotionEvent_getPointerId(ev, idx));
            break;

        case AMOTION_EVENT_ACTION_CANCEL:
            releaseAll();
            break;

        default:
            break;
    }
    return true;
}

void Input::pointerDown(int id, float x, float y) {
    {
        float bx, by, bw, bh;
        debugButtonRect(screenW_, screenH_, bx, by, bw, bh);
        if (x >= bx && x <= bx + bw && y >= by && y <= by + bh) { pendingDbg_ = true; return; }
        occButtonRect(screenW_, screenH_, bx, by, bw, bh);
        if (x >= bx && x <= bx + bw && y >= by && y <= by + bh) { pendingOcc_ = true; return; }
    }

    // 1) Pehle buttons check karo (thoda bada hit area, thumb ke liye)
    for (int i = 0; i < BTN_COUNT; i++) {
        Btn b = (Btn)i;
        if (!buttonActive(b, drive_)) continue;
        if (btnId_[i] >= 0) continue;
        float dx = x - buttonX(b, screenW_, screenH_, drive_);
        float dy = y - buttonY(b, screenW_, screenH_, drive_);
        float r = buttonRadius(b, screenH_, drive_) * (drive_ ? 1.1f : 1.25f);
        if (dx * dx + dy * dy <= r * r) {
            btnId_[i] = id;
            down_[i] = true;
            pendingPressed_[i] = true;
            return;
        }
    }

    // 2) Left side = floating joystick
    if (!drive_ && x < (float)screenW_ * 0.45f && joyId_ < 0) {
        joyId_ = id;
        joyBaseX_ = joyKnobX_ = x;
        joyBaseY_ = joyKnobY_ = y;
        moveX_ = moveY_ = 0;
        return;
    }

    // 3) Baaki jagah = camera look
    if (lookId_ < 0) {
        lookId_ = id;
        lastLookX_ = x;
        lastLookY_ = y;
    }
}

void Input::pointerMove(int id, float x, float y) {
    if (id == joyId_) {
        updateJoystick(x, y);
    } else if (id == lookId_) {
        float u = screenH_ > 0 ? (float)screenH_ : 1.0f;
        pendingLookX_ += (x - lastLookX_) / u;
        pendingLookY_ += (y - lastLookY_) / u;
        lastLookX_ = x;
        lastLookY_ = y;
    }
}

void Input::pointerUp(int id) {
    if (id == joyId_) {
        joyId_ = -1;
        moveX_ = moveY_ = 0;
    }
    if (id == lookId_) {
        lookId_ = -1;
    }
    for (int i = 0; i < BTN_COUNT; i++) {
        if (btnId_[i] == id) {
            btnId_[i] = -1;
            down_[i] = false;
        }
    }
}

void Input::releaseAll() {
    joyId_ = -1;
    lookId_ = -1;
    moveX_ = moveY_ = 0;
    for (int i = 0; i < BTN_COUNT; i++) {
        btnId_[i] = -1;
        down_[i] = false;
    }
}

void Input::updateJoystick(float x, float y) {
    float dx = x - joyBaseX_;
    float dy = y - joyBaseY_;
    float maxR = joyRadius(screenH_);
    float len = std::sqrt(dx * dx + dy * dy);

    if (len > maxR) {
        dx *= maxR / len;
        dy *= maxR / len;
        len = maxR;
    }
    joyKnobX_ = joyBaseX_ + dx;
    joyKnobY_ = joyBaseY_ + dy;

    float mag = len / maxR;           // 0..1
    const float dead = 0.12f;         // deadzone
    if (mag < dead) {
        moveX_ = moveY_ = 0;
    } else {
        float s = ((mag - dead) / (1.0f - dead)) / mag;
        moveX_ = (dx / maxR) * s;
        moveY_ = (-dy / maxR) * s;    // screen par upar = aage
    }
}

// ---------- Frame update ----------
void Input::update(float dt) {
    (void)dt;
    if (drive_) {
        // Gaadi: buttons se steering aur gas/brake (steering dheere dheere)
        float tx = (down_[BTN_RIGHT] ? 1.0f : 0.0f) - (down_[BTN_LEFT] ? 1.0f : 0.0f);
        float ty = (down_[BTN_GAS] ? 1.0f : 0.0f) - (down_[BTN_BRAKE] ? 1.0f : 0.0f);
        moveX_ += (tx - moveX_) * (1.0f - std::exp(-9.0f * dt));
        moveY_ = ty;
    }
    dbgFlag_ = pendingDbg_;
    occFlag_ = pendingOcc_;
    pendingDbg_ = pendingOcc_ = false;
    // Event thread me jama hua data is frame ke liye "final" karo
    lookX_ = pendingLookX_;
    lookY_ = pendingLookY_;
    pendingLookX_ = pendingLookY_ = 0;

    for (int i = 0; i < BTN_COUNT; i++) {
        pressed_[i] = pendingPressed_[i];
        pendingPressed_[i] = false;
    }
}