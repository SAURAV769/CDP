#pragma once
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <android/native_window.h>

class Renderer {
public:
    bool init(ANativeWindow* window);
    void shutdown();          // safe to call multiple times
    void resize();            // surface size dobara padhta hai

    void beginFrame();
    void endFrame();

    void setClearColor(float r, float g, float b) { clr_[0] = r; clr_[1] = g; clr_[2] = b; }

    bool isReady() const { return ready_; }
    int  width()  const { return width_; }
    int  height() const { return height_; }
    float aspect() const { return height_ > 0 ? (float)width_ / (float)height_ : 1.0f; }

    // Har init() par badhta hai. Shader/Mesh jaise GL resources context ke
    // sath khatam ho jate hain, isliye jab ye number badle to unhe dobara banana hoga.
    int contextGeneration() const { return generation_; }

private:
    EGLDisplay display_ = EGL_NO_DISPLAY;
    EGLSurface surface_ = EGL_NO_SURFACE;
    EGLContext context_ = EGL_NO_CONTEXT;
    EGLConfig  config_  = nullptr;

    bool ready_ = false;
    int  width_ = 0, height_ = 0;
    int  generation_ = 0;
    float clr_[3] = {0.95f, 0.55f, 0.45f};   // sunset-pink default sky

    bool chooseConfig(int depthBits);
};