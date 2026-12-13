#include "Renderer.h"
#include "Log.h"

#ifndef EGL_OPENGL_ES3_BIT
#define EGL_OPENGL_ES3_BIT 0x00000040
#endif

bool Renderer::chooseConfig(int depthBits) {
    const EGLint attribs[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_SURFACE_TYPE,    EGL_WINDOW_BIT,
        EGL_RED_SIZE,   8,
        EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE,  8,
        EGL_DEPTH_SIZE, depthBits,
        EGL_NONE
    };
    EGLint count = 0;
    return eglChooseConfig(display_, attribs, &config_, 1, &count) && count > 0;
}

bool Renderer::init(ANativeWindow* window) {
    if (ready_) shutdown();

    display_ = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (display_ == EGL_NO_DISPLAY || !eglInitialize(display_, nullptr, nullptr)) {
        LOGE("eglInitialize failed");
        return false;
    }

    // Pehle 24-bit depth (open world me z-fighting kam), na mile to 16-bit
    if (!chooseConfig(24) && !chooseConfig(16)) {
        LOGE("No suitable EGL config (GLES3 supported nahi?)");
        shutdown();
        return false;
    }

    EGLint format = 0;
    eglGetConfigAttrib(display_, config_, EGL_NATIVE_VISUAL_ID, &format);
    ANativeWindow_setBuffersGeometry(window, 0, 0, format);

    surface_ = eglCreateWindowSurface(display_, config_, window, nullptr);
    if (surface_ == EGL_NO_SURFACE) {
        LOGE("eglCreateWindowSurface failed: 0x%x", eglGetError());
        shutdown();
        return false;
    }

    const EGLint ctxAttribs[] = { EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE };
    context_ = eglCreateContext(display_, config_, EGL_NO_CONTEXT, ctxAttribs);
    if (context_ == EGL_NO_CONTEXT) {
        LOGE("eglCreateContext failed: 0x%x", eglGetError());
        shutdown();
        return false;
    }

    if (!eglMakeCurrent(display_, surface_, surface_, context_)) {
        LOGE("eglMakeCurrent failed: 0x%x", eglGetError());
        shutdown();
        return false;
    }

    eglSwapInterval(display_, 1);   // vsync: 60 FPS cap, battery bachti hai

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    ready_ = true;
    generation_++;
    resize();

    LOGI("GL: %s | %s", glGetString(GL_RENDERER), glGetString(GL_VERSION));
    return true;
}

void Renderer::shutdown() {
    if (display_ != EGL_NO_DISPLAY) {
        eglMakeCurrent(display_, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (context_ != EGL_NO_CONTEXT) eglDestroyContext(display_, context_);
        if (surface_ != EGL_NO_SURFACE) eglDestroySurface(display_, surface_);
        eglTerminate(display_);
    }
    display_ = EGL_NO_DISPLAY;
    surface_ = EGL_NO_SURFACE;
    context_ = EGL_NO_CONTEXT;
    ready_ = false;
}

void Renderer::resize() {
    if (!ready_) return;
    EGLint w = 0, h = 0;
    eglQuerySurface(display_, surface_, EGL_WIDTH, &w);
    eglQuerySurface(display_, surface_, EGL_HEIGHT, &h);
    width_ = w;
    height_ = h;
    glViewport(0, 0, width_, height_);
}

void Renderer::beginFrame() {
    if (!ready_) return;

    // Rotation ke baad size badal sakta hai
    EGLint w = 0, h = 0;
    eglQuerySurface(display_, surface_, EGL_WIDTH, &w);
    eglQuerySurface(display_, surface_, EGL_HEIGHT, &h);
    if (w != width_ || h != height_) resize();

    glClearColor(clr_[0], clr_[1], clr_[2], 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void Renderer::endFrame() {
    if (!ready_) return;
    if (!eglSwapBuffers(display_, surface_)) {
        EGLint err = eglGetError();
        LOGW("eglSwapBuffers failed: 0x%x", err);
        if (err == EGL_BAD_SURFACE || err == EGL_BAD_NATIVE_WINDOW ||
            err == EGL_CONTEXT_LOST || err == EGL_BAD_CONTEXT) {
            shutdown();   // agla APP_CMD_INIT_WINDOW par dobara init hoga
        }
    }
}