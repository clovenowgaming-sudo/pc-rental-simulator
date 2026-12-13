#include <android_native_app_glue.h>
#include <android/input.h>
#include <android/log.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <time.h>
#include "game.h"

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "pcrentalsim", __VA_ARGS__)

struct EngineState {
    android_app* app = nullptr;
    EGLDisplay display = EGL_NO_DISPLAY;
    EGLSurface surface = EGL_NO_SURFACE;
    EGLContext context = EGL_NO_CONTEXT;
    int width = 0, height = 0;
    bool ready = false;
    Game game;
    struct timespec lastTime{};
};

static bool InitDisplay(EngineState* st) {
    const EGLint attribs[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_BLUE_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_RED_SIZE, 8,
        EGL_DEPTH_SIZE, 16,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
        EGL_NONE
    };
    EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    eglInitialize(display, nullptr, nullptr);

    EGLConfig config;
    EGLint numConfigs;
    eglChooseConfig(display, attribs, &config, 1, &numConfigs);

    EGLint format;
    eglGetConfigAttrib(display, config, EGL_NATIVE_VISUAL_ID, &format);
    ANativeWindow_setBuffersGeometry(st->app->window, 0, 0, format);

    EGLSurface surface = eglCreateWindowSurface(display, config, st->app->window, nullptr);
    const EGLint ctxAttribs[] = { EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE };
    EGLContext context = eglCreateContext(display, config, nullptr, ctxAttribs);

    if (eglMakeCurrent(display, surface, surface, context) == EGL_FALSE) {
        LOGI("eglMakeCurrent failed");
        return false;
    }

    EGLint w, h;
    eglQuerySurface(display, surface, EGL_WIDTH, &w);
    eglQuerySurface(display, surface, EGL_HEIGHT, &h);

    st->display = display; st->surface = surface; st->context = context;
    st->width = w; st->height = h;

    st->game.Init();
    st->game.Resize(w, h);
    st->ready = true;
    clock_gettime(CLOCK_MONOTONIC, &st->lastTime);
    return true;
}

static void TermDisplay(EngineState* st) {
    if (st->display != EGL_NO_DISPLAY) {
        eglMakeCurrent(st->display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (st->context != EGL_NO_CONTEXT) eglDestroyContext(st->display, st->context);
        if (st->surface != EGL_NO_SURFACE) eglDestroySurface(st->display, st->surface);
        eglTerminate(st->display);
    }
    st->display = EGL_NO_DISPLAY;
    st->context = EGL_NO_CONTEXT;
    st->surface = EGL_NO_SURFACE;
    st->ready = false;
}

static void DrawFrame(EngineState* st) {
    if (!st->ready) return;
    struct timespec now{};
    clock_gettime(CLOCK_MONOTONIC, &now);
    float dt = (float)(now.tv_sec - st->lastTime.tv_sec) + (float)(now.tv_nsec - st->lastTime.tv_nsec) / 1e9f;
    st->lastTime = now;
    if (dt > 0.1f) dt = 0.1f; // clamp spikes (e.g. after resume)

    st->game.Update(dt);
    st->game.Render();
    eglSwapBuffers(st->display, st->surface);
}

static int32_t HandleInput(android_app* app, AInputEvent* event) {
    auto* st = (EngineState*)app->userData;
    if (AInputEvent_getType(event) == AINPUT_EVENT_TYPE_MOTION) {
        int32_t action = AMotionEvent_getAction(event) & AMOTION_EVENT_ACTION_MASK;
        if (action == AMOTION_EVENT_ACTION_DOWN) {
            float x = AMotionEvent_getX(event, 0);
            float y = AMotionEvent_getY(event, 0);
            st->game.OnTouchDown(x, y);
            return 1;
        }
    }
    return 0;
}

static void HandleCmd(android_app* app, int32_t cmd) {
    auto* st = (EngineState*)app->userData;
    switch (cmd) {
        case APP_CMD_INIT_WINDOW:
            if (app->window != nullptr) InitDisplay(st);
            break;
        case APP_CMD_TERM_WINDOW:
            TermDisplay(st);
            break;
        case APP_CMD_WINDOW_RESIZED:
        case APP_CMD_CONFIG_CHANGED:
            if (st->ready) {
                EGLint w, h;
                eglQuerySurface(st->display, st->surface, EGL_WIDTH, &w);
                eglQuerySurface(st->display, st->surface, EGL_HEIGHT, &h);
                st->width = w; st->height = h;
                st->game.Resize(w, h);
            }
            break;
        default:
            break;
    }
}

void android_main(android_app* app) {
    EngineState state;
    state.app = app;
    app->userData = &state;
    app->onAppCmd = HandleCmd;
    app->onInputEvent = HandleInput;

    while (true) {
        int events;
        android_poll_source* source;
        while (ALooper_pollAll(state.ready ? 0 : -1, nullptr, &events, (void**)&source) >= 0) {
            if (source != nullptr) source->process(app, source);
            if (app->destroyRequested != 0) {
                TermDisplay(&state);
                return;
            }
        }
        DrawFrame(&state);
    }
}
