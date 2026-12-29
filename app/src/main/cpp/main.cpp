#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>
#include <android/input.h>
#include <android/log.h>
#include <android/native_window.h>
#include <game-activity/GameActivity.h>
#include <game-activity/native_app_glue/android_native_app_glue.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>

#include "renderer.h"

#ifndef EGL_OPENGL_ES3_BIT
#define EGL_OPENGL_ES3_BIT EGL_OPENGL_ES3_BIT_KHR
#endif

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "MyGame", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "MyGame", __VA_ARGS__)

namespace {

constexpr float kTwoPi = 6.28318530718f;

struct Engine {
    EGLDisplay display = EGL_NO_DISPLAY;
    EGLSurface surface = EGL_NO_SURFACE;
    EGLContext context = EGL_NO_CONTEXT;
    int width = 0;
    int height = 0;
    bool animating = false;
    bool has_focus = false;

    Renderer renderer;
    float yaw = 0.6f;
    float pitch = 0.4f;

    int32_t active_pointer_id = -1;
    float last_x = 0.0f;
    float last_y = 0.0f;
};

void term_egl(Engine* e) {
    if (e->display != EGL_NO_DISPLAY) {
        if (e->surface != EGL_NO_SURFACE && e->context != EGL_NO_CONTEXT) {
            if (eglMakeCurrent(e->display, e->surface, e->surface, e->context)) {
                e->renderer.destroy();
            }
        }
        eglMakeCurrent(e->display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (e->context != EGL_NO_CONTEXT) eglDestroyContext(e->display, e->context);
        if (e->surface != EGL_NO_SURFACE) eglDestroySurface(e->display, e->surface);
        eglTerminate(e->display);
    }
    e->display = EGL_NO_DISPLAY;
    e->surface = EGL_NO_SURFACE;
    e->context = EGL_NO_CONTEXT;
    e->animating = false;
}

bool init_egl(android_app* app, Engine* e) {
    if (e->display != EGL_NO_DISPLAY) term_egl(e);

    const EGLint attribs[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_SURFACE_TYPE,    EGL_WINDOW_BIT,
        EGL_RED_SIZE,        8,
        EGL_GREEN_SIZE,      8,
        EGL_BLUE_SIZE,       8,
        EGL_DEPTH_SIZE,      24,
        EGL_NONE
    };
    const EGLint ctx_attribs[] = {
        EGL_CONTEXT_CLIENT_VERSION, 3,
        EGL_NONE
    };

    e->display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (e->display == EGL_NO_DISPLAY || !eglInitialize(e->display, nullptr, nullptr)) {
        LOGE("eglInitialize failed");
        term_egl(e);
        return false;
    }

    EGLConfig config = nullptr;
    EGLint num_configs = 0;
    if (!eglChooseConfig(e->display, attribs, &config, 1, &num_configs) || num_configs < 1) {
        LOGE("eglChooseConfig failed");
        term_egl(e);
        return false;
    }

    EGLint format = 0;
    eglGetConfigAttrib(e->display, config, EGL_NATIVE_VISUAL_ID, &format);
    ANativeWindow_setBuffersGeometry(app->window, 0, 0, format);

    e->surface = eglCreateWindowSurface(e->display, config, app->window, nullptr);
    e->context = eglCreateContext(e->display, config, EGL_NO_CONTEXT, ctx_attribs);
    if (e->surface == EGL_NO_SURFACE || e->context == EGL_NO_CONTEXT) {
        LOGE("Failed to create EGL surface or context");
        term_egl(e);
        return false;
    }

    if (!eglMakeCurrent(e->display, e->surface, e->surface, e->context)) {
        LOGE("eglMakeCurrent failed");
        term_egl(e);
        return false;
    }

    eglQuerySurface(e->display, e->surface, EGL_WIDTH, &e->width);
    eglQuerySurface(e->display, e->surface, EGL_HEIGHT, &e->height);

    if (!e->renderer.init(app->activity->assetManager)) {
        term_egl(e);
        return false;
    }
    e->renderer.resize(e->width, e->height);
    eglSwapInterval(e->display, 1);

    LOGI("EGL ready: %dx%d", e->width, e->height);
    return true;
}

void sync_surface_size(Engine* e) {
    if (e->display == EGL_NO_DISPLAY || e->surface == EGL_NO_SURFACE) return;
    int w = 0;
    int h = 0;
    eglQuerySurface(e->display, e->surface, EGL_WIDTH, &w);
    eglQuerySurface(e->display, e->surface, EGL_HEIGHT, &h);
    if (w > 0 && h > 0 && (w != e->width || h != e->height)) {
        e->width = w;
        e->height = h;
        e->renderer.resize(w, h);
    }
}

void handle_cmd(android_app* app, int32_t cmd) {
    auto* e = static_cast<Engine*>(app->userData);
    switch (cmd) {
        case APP_CMD_INIT_WINDOW:
            if (app->window != nullptr && init_egl(app, e)) {
                e->animating = true;
                e->renderer.render(e->yaw, e->pitch);
                eglSwapBuffers(e->display, e->surface);
            }
            break;
        case APP_CMD_TERM_WINDOW:
            term_egl(e);
            break;
        case APP_CMD_GAINED_FOCUS:
            e->has_focus = true;
            if (e->display != EGL_NO_DISPLAY) e->animating = true;
            break;
        case APP_CMD_LOST_FOCUS:
            e->has_focus = false;
            e->animating = false;
            e->active_pointer_id = -1;
            break;
        case APP_CMD_WINDOW_RESIZED:
            sync_surface_size(e);
            break;
    }
}

void handle_input(android_app* app, Engine* e) {
    android_input_buffer* buf = android_app_swap_input_buffers(app);
    if (!buf) return;

    for (uint64_t i = 0; i < buf->motionEventsCount; ++i) {
        const GameActivityMotionEvent& ev = buf->motionEvents[i];
        if (ev.pointerCount == 0) continue;

        const int32_t action = ev.action & AMOTION_EVENT_ACTION_MASK;

        if (action == AMOTION_EVENT_ACTION_DOWN) {
            e->active_pointer_id = ev.pointers[0].id;
            e->last_x = GameActivityPointerAxes_getX(&ev.pointers[0]);
            e->last_y = GameActivityPointerAxes_getY(&ev.pointers[0]);
        } else if (action == AMOTION_EVENT_ACTION_MOVE && e->active_pointer_id != -1) {
            for (uint32_t p = 0; p < ev.pointerCount; ++p) {
                if (ev.pointers[p].id == e->active_pointer_id) {
                    const float x = GameActivityPointerAxes_getX(&ev.pointers[p]);
                    const float y = GameActivityPointerAxes_getY(&ev.pointers[p]);
                    e->yaw += (x - e->last_x) * 0.008f;
                    e->pitch = std::clamp(e->pitch + (y - e->last_y) * 0.008f, -1.5f, 1.5f);
                    e->last_x = x;
                    e->last_y = y;
                    break;
                }
            }
        } else if (action == AMOTION_EVENT_ACTION_POINTER_UP) {
            const int32_t idx = (ev.action & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK)
                                >> AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
            if (idx >= 0 && static_cast<uint32_t>(idx) < ev.pointerCount &&
                ev.pointers[idx].id == e->active_pointer_id) {
                e->active_pointer_id = -1;
            }
        } else if (action == AMOTION_EVENT_ACTION_UP || action == AMOTION_EVENT_ACTION_CANCEL) {
            e->active_pointer_id = -1;
        }
    }

    android_app_clear_motion_events(buf);
    android_app_clear_key_events(buf);
}

}  // namespace

extern "C" void android_main(struct android_app* app) {
    Engine engine;
    app->userData = &engine;
    app->onAppCmd = handle_cmd;
    android_app_set_key_event_filter(app, nullptr);
    android_app_set_motion_event_filter(app, nullptr);

    using Clock = std::chrono::steady_clock;
    auto prev_time = Clock::now();

    while (true) {
        int events = 0;
        android_poll_source* source = nullptr;
        while (ALooper_pollOnce(engine.animating ? 0 : -1, nullptr, &events, (void**)&source) >= 0) {
            if (source != nullptr) source->process(app, source);
            if (app->destroyRequested != 0) {
                term_egl(&engine);
                return;
            }
        }

        handle_input(app, &engine);

        const auto now = Clock::now();
        const float dt = std::min(std::chrono::duration<float>(now - prev_time).count(), 0.05f);
        prev_time = now;

        if (engine.animating && engine.display != EGL_NO_DISPLAY) {
            sync_surface_size(&engine);

            // Slowly spin when not dragging
            if (engine.active_pointer_id == -1) {
                engine.yaw = std::fmod(engine.yaw + dt * 0.9f, kTwoPi);
            }

            engine.renderer.render(engine.yaw, engine.pitch);
            if (!eglSwapBuffers(engine.display, engine.surface)) {
                LOGE("eglSwapBuffers failed: 0x%x", eglGetError());
                term_egl(&engine);
            }
        }
    }
}
