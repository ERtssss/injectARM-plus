#include "ImGuiOverlay.h"

#include <atomic>
#include <cstring>
#include <dlfcn.h>

#include <EGL/egl.h>
#include <android/input.h>
#include <android/native_window.h>

#include "Dobby/dobby.h"
#include "Log.h"
#include "Server/Server.h"
#include "Server/Sources/Socket/protocol.h"
#include "backends/imgui_impl_android.h"
#include "backends/imgui_impl_opengl3.h"
#include "imgui.h"

namespace {

std::atomic<bool> gHooksInstalled(false);
std::atomic<bool> gImGuiInitialized(false);
bool gUseImGuiInput = false;
ANativeWindow *gWindow = nullptr;

EGLSurface (*origCreateWindowSurface)(EGLDisplay, EGLConfig, EGLNativeWindowType, const EGLint *) = nullptr;
EGLBoolean (*origSwapBuffers)(EGLDisplay, EGLSurface) = nullptr;
int32_t (*origInputEvent)(AInputQueue *, AInputEvent *) = nullptr;

EGLSurface hookCreateWindowSurface(EGLDisplay dpy, EGLConfig config,
                                   EGLNativeWindowType win, const EGLint *attrib_list) {
    gWindow = static_cast<ANativeWindow *>(win);
    if (origCreateWindowSurface != nullptr) {
        return origCreateWindowSurface(dpy, config, win, attrib_list);
    }
    return EGL_NO_SURFACE;
}

EGLBoolean hookSwapBuffers(EGLDisplay dpy, EGLSurface surface) {
    if (gWindow != nullptr && eglGetCurrentContext() != EGL_NO_CONTEXT) {
        if (!gImGuiInitialized.load()) {
            const int width = ANativeWindow_getWidth(gWindow);
            const int height = ANativeWindow_getHeight(gWindow);
            if (width > 0 && height > 0) {
                IMGUI_CHECKVERSION();
                ImGui::CreateContext();
                ImGuiIO &io = ImGui::GetIO();
                io.DisplaySize = ImVec2(static_cast<float>(width), static_cast<float>(height));
                io.ConfigFlags |= ImGuiConfigFlags_IsTouchScreen;
                ImGui::StyleColorsDark();
                if (ImGui_ImplAndroid_Init(gWindow) && ImGui_ImplOpenGL3_Init("#version 300 es")) {
                    gImGuiInitialized.store(true);
                }
            }
        }

        if (gImGuiInitialized.load()) {
            const int width = ANativeWindow_getWidth(gWindow);
            const int height = ANativeWindow_getHeight(gWindow);
            ImGuiIO &io = ImGui::GetIO();
            io.DisplaySize = ImVec2(static_cast<float>(width), static_cast<float>(height));

            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplAndroid_NewFrame();
            ImGui::NewFrame();

            ImGui::SetNextWindowPos(ImVec2(20.0f, 20.0f), ImGuiCond_FirstUseEver);
            ImGui::SetNextWindowSize(ImVec2(300.0f, 140.0f), ImGuiCond_FirstUseEver);
            if (ImGui::Begin("injectARM+")) {
                ImGui::Text("%s", INJECT_TARGET_PACKAGE);
                bool enabled = injectarmplus::isFeatureEnabled(2);
                if (ImGui::Checkbox("Feature 2", &enabled)) {
                    injectarmplus::setFeatureEnabled(2, enabled);
                }
                ImGui::Text("State: %s", enabled ? "ON" : "OFF");
            }
            ImGui::End();

            ImGui::Render();
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        }
    }

    if (origSwapBuffers != nullptr) {
        return origSwapBuffers(dpy, surface);
    }
    return EGL_FALSE;
}

int32_t hookInputEvent(AInputQueue *queue, AInputEvent *event) {
    if (gImGuiInitialized.load() && event != nullptr) {
        ImGui_ImplAndroid_HandleInputEvent(event);
    }
    if (origInputEvent != nullptr) {
        return origInputEvent(queue, event);
    }
    return 0;
}

void installHooks() {
    bool expected = false;
    if (!gHooksInstalled.compare_exchange_strong(expected, true)) {
        return;
    }

    void *eglLib = dlopen("libEGL.so", RTLD_NOW);
    if (eglLib != nullptr) {
        void *createSurface = dlsym(eglLib, "eglCreateWindowSurface");
        void *swapBuffers = dlsym(eglLib, "eglSwapBuffers");
        if (createSurface != nullptr) {
            DobbyHook(createSurface, reinterpret_cast<void *>(hookCreateWindowSurface),
                      reinterpret_cast<void **>(&origCreateWindowSurface));
        }
        if (swapBuffers != nullptr) {
            DobbyHook(swapBuffers, reinterpret_cast<void *>(hookSwapBuffers),
                      reinterpret_cast<void **>(&origSwapBuffers));
        }
    }

    void *androidLib = dlopen("libandroid.so", RTLD_NOW);
    if (androidLib != nullptr) {
        void *inputEvent = dlsym(androidLib, "AInputQueue_preDispatchEvent");
        if (inputEvent != nullptr) {
            DobbyHook(inputEvent, reinterpret_cast<void *>(hookInputEvent),
                      reinterpret_cast<void **>(&origInputEvent));
        }
    }

    gUseImGuiInput = origInputEvent != nullptr;
    ALOGD("injectarmplus imgui hooks: egl=%d input=%d", origSwapBuffers != nullptr,
          gUseImGuiInput);
}

}

void injectarmplus::startImGui(const char *packageName) {
    if (!injectarmplus::isTargetPackage(packageName)) {
        return;
    }
    installHooks();
}
