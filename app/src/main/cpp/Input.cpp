#include "Input.h"
#include <cmath>

// ---------- Button layout (screen height ke hisab se, har phone par same feel) ----------
float Input::buttonX(Btn b, int w, int h) {
    float u = (float)h;
    switch (b) {
        case BTN_ACTION: return (float)w - 0.18f * u;
        case BTN_JUMP:   return (float)w - 0.40f * u;
        default:         return (float)w - 0.14f * u;   // SPRINT
    }
}

float Input::buttonY(Btn b, int w, int h) {
    (void)w;
    float u = (float)h;
    switch (b) {
        case BTN_ACTION: return u - 0.30f * u;
        case BTN_JUMP:   return u - 0.14f * u;
        default:         return u - 0.55f * u;          // SPRINT
    }
}

float Input::buttonRadius(Btn b, int h) {
    return (b == BTN_ACTION ? 0.10f : 0.08f) * (float)h;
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
    // 1) Pehle buttons check karo (thoda bada hit area, thumb ke liye)
    for (int i = 0; i < BTN_COUNT; i++) {
        Btn b = (Btn)i;
        if (btnId_[i] >= 0) continue;
        float dx = x - buttonX(b, screenW_, screenH_);
        float dy = y - buttonY(b, screenW_, screenH_);
        float r = buttonRadius(b, screenH_) * 1.25f;
        if (dx * dx + dy * dy <= r * r) {
            btnId_[i] = id;
            down_[i] = true;
            pendingPressed_[i] = true;
            return;
        }
    }

    // 2) Left side = floating joystick
    if (x < (float)screenW_ * 0.45f && joyId_ < 0) {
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
    // Event thread me jama hua data is frame ke liye "final" karo
    lookX_ = pendingLookX_;
    lookY_ = pendingLookY_;
    pendingLookX_ = pendingLookY_ = 0;

    for (int i = 0; i < BTN_COUNT; i++) {
        pressed_[i] = pendingPressed_[i];
        pendingPressed_[i] = false;
    }
}