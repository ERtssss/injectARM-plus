#include "GameFeatureHook.h"

#include "../Dobby/dobby.h"
#include "../Log.h"
#include "../SDK/Unity/Il2Cpp.h"
#include "../Utils/FbLog.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <pthread.h>
#include <set>
#include <string>
#include <vector>
#include <unordered_map>
#include <fstream>
#include <unistd.h>
#include <vector>

#include <dlfcn.h>
#include <GLES2/gl2.h>

namespace {

const char *kGameImage = "Assembly-CSharp.dll";
const char *kCoreImage = "UnityEngine.CoreModule.dll";
const char *kLegacyCoreImage = "UnityEngine.dll";
const char *kPhysicsImage = "UnityEngine.PhysicsModule.dll";
const char *kAcNamespace = "CodeStage.AntiCheat.Detectors";

enum FeatureId {
    FeatureNoDeath = 0,
    FeatureInfiniteAmmo = 1,
    FeatureNoRecoil = 2,
    FeatureNoSpread = 3,
    FeatureFastReload = 4,
    FeatureNoFallDamage = 5,
    FeatureSuperJump = 6,
    FeatureSpeedMultiplier = 7,
    FeatureDamageMultiplier = 8,
    FeatureWeaponDamage = 9,
    FeatureEsp = 10,
    FeatureAimbot = 11,
    FeatureRapidFire = 12,
    FeatureAlwaysSilenced = 13,
    FeatureAutoRespawn = 14,
    FeatureFlyHack = 15,
    FeatureClimbJumping = 16,
    FeatureFlySpeed = 17,
    FeatureAntiCheatBypass = 18,
    FeatureUnlockedSkins = 19,
    FeatureUnderground = 20,
    FeatureAutoFireAim = 21,
    FeatureEspDistance = 22,
    FeatureAimDistance = 23,
    FeatureAutoFireDelay = 24,
    FeatureJumpMultiplier = 25,
    FeatureUndergroundDepth = 26,
    FeatureAimBone = 27,
    FeatureEspLine = 28,
    FeatureEspBox = 29,
    FeatureSilentAim360 = 30,
    FeatureSilentAimScreen = 31,
    FeatureSilentAimLos = 32,
    FeatureAimFov = 33,
    FeatureScreenRadius = 34,
    FeatureEspName = 35,
    FeatureEspHealth = 36,
    FeatureEspWeapon = 37,
    FeatureEspSkeleton = 38,
    FeatureEspDistanceText = 39,
    FeatureEspRadar = 40,
    FeatureRadarRange = 41,
    FeatureChams = 42,
    FeatureDeviceSpoof = 43,
    FeatureEspArrows = 44,
    FeatureEspOutline = 45,
    FeatureLineOrigin = 46,
    FeatureEspTeammates = 47,
    FeatureAimFovCircle = 48,
    FeatureAimSmoothing = 49,
    FeatureCrosshair = 50,
    FeatureFpsCounter = 51,
    FeatureWatermark = 52,
    FeatureFovChanger = 53,
    FeatureEspBoxColor = 54,
    FeatureEspLineColor = 55,
    FeatureEspTextColor = 56,
    FeatureEspSkeletonColor = 57,
    FeatureEspThickness = 58,
    FeatureChamsWalls = 59,
    FeatureChamsRainbow = 60,
    FeatureChamsAlpha = 61,
    FeatureChamsColor = 62,
    FeatureChamsTeammates = 63,
    FeatureRainbowEsp = 64,
    FeatureRainbowSpeed = 65,
    FeatureGlChams = 66,
    FeatureGlWireframe = 67,
    FeatureGlOutline = 68,
    FeatureGlWidth = 69,
    FeatureGlShader = 70,
    FeatureGlDumpShaders = 71,
    FeatureGlStyle = 72,
    FeatureGlShowVisible = 73,
    FeatureGlShowHidden = 74,
    FeatureGlVisColor = 75,
    FeatureGlHidColor = 76,
    FeatureGlAlpha = 77,
    FeatureGlRainbow = 78,
    FeatureGlPulse = 79,
    FeatureChamsStyle = 80,
    FeatureChamsWallColor = 81,
    FeatureChamsShowVisible = 82,
    FeatureChamsShowWall = 83,
    FeatureChamsGlow = 84,
    FeatureChamsDistance = 85,
    FeatureGlOutlineColor = 86,
    FeatureGlOutlineWidth = 87,
    FeatureGlNoDepth = 88,
    FeatureGlRainbowSpeed = 89,
    FeatureGlPulseSpeed = 90,
    FeatureCount = 91,
};

const uint64_t kHookPlayerStart = 1ULL << 0;
const uint64_t kHookPlayerUpdate = 1ULL << 1;
const uint64_t kHookLocalUpdate = 1ULL << 2;
const uint64_t kHookWeaponUpdate = 1ULL << 3;
const uint64_t kHookPlayerLate = 1ULL << 4;
const uint64_t kHookEnemyLate = 1ULL << 5;
const uint64_t kHookBot = 1ULL << 6;
const uint64_t kHookFire = 1ULL << 7;
const uint64_t kHookMove = 1ULL << 8;
const uint64_t kHookGrounded = 1ULL << 9;
const uint64_t kHookDamage = 1ULL << 10;
const uint64_t kHookDie = 1ULL << 11;
const uint64_t kHookSpeed = 1ULL << 12;
const uint64_t kHookDamageMul = 1ULL << 13;
const uint64_t kHookName = 1ULL << 14;
const uint64_t kHookAcInjectionStart = 1ULL << 15;
const uint64_t kHookAcInjectionDetected = 1ULL << 16;
const uint64_t kHookAcInjectionAssemblyLoaded = 1ULL << 17;
const uint64_t kHookAcInjectionFind = 1ULL << 18;
const uint64_t kHookAcAssemblyAllowed = 1ULL << 19;
const uint64_t kHookAcAssemblyHash = 1ULL << 20;
const uint64_t kHookAcObscuredStart = 1ULL << 21;
const uint64_t kHookAcObscuredDetected = 1ULL << 22;
const uint64_t kHookAcSpeedStart = 1ULL << 23;
const uint64_t kHookAcWallStart = 1ULL << 24;
const uint64_t kHookAcWallInit = 1ULL << 25;
const uint64_t kHookAcWallDetect = 1ULL << 26;
const uint64_t kHookAcAcmSlow = 1ULL << 27;
const uint64_t kHookAcAcmMy = 1ULL << 28;
const uint64_t kHookAcAcmStatic = 1ULL << 29;
const uint64_t kHookAcAcmPrepare = 1ULL << 30;
const uint64_t kHookAcBanned = 1ULL << 31;
const uint64_t kHookAntiCheat = kHookAcInjectionStart | kHookAcInjectionDetected |
        kHookAcInjectionAssemblyLoaded | kHookAcInjectionFind | kHookAcAssemblyAllowed |
        kHookAcAssemblyHash | kHookAcObscuredStart | kHookAcObscuredDetected |
        kHookAcSpeedStart | kHookAcWallStart | kHookAcWallInit | kHookAcWallDetect |
        kHookAcAcmSlow | kHookAcAcmMy | kHookAcAcmStatic | kHookAcAcmPrepare | kHookAcBanned;
const uint64_t kHookSkin = 1ULL << 32;
const uint64_t kHookCreateShot = 1ULL << 33;
const uint64_t kHookCameraFov = 1ULL << 34;
const uint64_t kHookPlayerSerialize = 1ULL << 35;

std::atomic<bool> gNoDeath(false);
std::atomic<bool> gInfiniteAmmo(false);
std::atomic<bool> gNoRecoil(false);
std::atomic<bool> gNoSpread(false);
std::atomic<bool> gFastReload(false);
std::atomic<bool> gNoFallDamage(false);
std::atomic<bool> gSuperJump(false);
std::atomic<bool> gEsp(false);
std::atomic<bool> gAimbot(false);
std::atomic<bool> gRapidFire(false);
std::atomic<bool> gAlwaysSilenced(false);
std::atomic<bool> gAutoRespawn(false);
std::atomic<bool> gFlyHack(false);
std::atomic<bool> gClimbJumping(false);
std::atomic<bool> gAntiCheatBypass(false);
std::atomic<bool> gUnlockedSkins(false);
std::atomic<bool> gUnderground(false);
std::atomic<bool> gAutoFireAim(false);
std::atomic<float> gSpeedMultiplier(1.0f);
std::atomic<float> gDamageMultiplier(1.0f);
std::atomic<float> gWeaponDamageMultiplier(1.0f);
std::atomic<float> gFlySpeed(0.0f);
std::atomic<float> gEspDistance(500.0f);
std::atomic<float> gAimDistance(500.0f);
std::atomic<float> gAutoFireDelay(0.1f);
std::atomic<float> gJumpMultiplier(3.0f);
std::atomic<float> gUndergroundDepth(30.0f);
std::atomic<int> gAimBone(0);
std::atomic<bool> gEspLine(true);
std::atomic<bool> gEspBox(true);
std::atomic<bool> gSilentAim360(false);
std::atomic<bool> gSilentAimScreen(false);
std::atomic<bool> gSilentAimLos(false);
std::atomic<float> gAimFov(180.0f);
std::atomic<float> gScreenRadius(150.0f);
std::atomic<bool> gEspName(true);
std::atomic<bool> gEspHealth(true);
std::atomic<bool> gEspWeapon(true);
std::atomic<bool> gEspSkeleton(false);
std::atomic<bool> gEspDistanceText(true);
std::atomic<bool> gEspRadar(false);
std::atomic<float> gRadarRange(100.0f);
std::atomic<bool> gChams(false);
std::atomic<bool> gDeviceSpoof(false);
std::atomic<bool> gEspArrows(false);
std::atomic<bool> gEspOutline(false);
std::atomic<int> gLineOrigin(0);
std::atomic<bool> gEspTeammates(false);
std::atomic<bool> gTeamsDegenerate(false);
std::atomic<bool> gAimFovCircle(false);
std::atomic<int> gAimSmoothing(1);
std::atomic<bool> gCrosshair(false);
std::atomic<bool> gFpsCounter(false);
std::atomic<bool> gWatermark(false);
std::atomic<int> gFovChanger(0);
std::atomic<float> gEspColorR(0.0f);
std::atomic<float> gEspColorG(1.0f);
std::atomic<float> gEspColorB(1.0f);
std::atomic<float> gEspBoxColorR(0.0f); std::atomic<float> gEspBoxColorG(1.0f); std::atomic<float> gEspBoxColorB(1.0f);
std::atomic<float> gEspLineColorR(0.0f); std::atomic<float> gEspLineColorG(1.0f); std::atomic<float> gEspLineColorB(1.0f);
std::atomic<float> gEspTextColorR(1.0f); std::atomic<float> gEspTextColorG(1.0f); std::atomic<float> gEspTextColorB(1.0f);
std::atomic<float> gEspSkeletonColorR(1.0f); std::atomic<float> gEspSkeletonColorG(0.6f); std::atomic<float> gEspSkeletonColorB(0.0f);
std::atomic<int> gEspThickness(1);
std::atomic<bool> gChamsWalls(true);
std::atomic<bool> gChamsRainbow(false);
std::atomic<int> gChamsAlpha(100);
std::atomic<float> gChamsColorR(0.0f); std::atomic<float> gChamsColorG(1.0f); std::atomic<float> gChamsColorB(1.0f);
std::atomic<bool> gChamsTeammates(false);
std::atomic<int> gChamsStyle(0);
std::atomic<float> gChamsWallR(1.0f); std::atomic<float> gChamsWallG(0.0f); std::atomic<float> gChamsWallB(0.0f);
std::atomic<bool> gChamsShowVisible(true);
std::atomic<bool> gChamsShowWall(true);
std::atomic<int> gChamsGlow(0);
std::atomic<int> gChamsDistance(500);
std::atomic<bool> gRainbowEsp(false);
std::atomic<int> gRainbowSpeed(3);
std::atomic<bool> gGlChams(false);
std::atomic<bool> gGlWireframe(false);
std::atomic<bool> gGlOutline(false);
std::atomic<int> gGlWidth(2);
std::atomic<int> gGlShader(0);
std::atomic<bool> gGlHooked(false);
std::atomic<bool> gGlDumpShaders(true);
std::atomic<int> gGlMode(0);
std::atomic<float> gGlVisR(0.0f); std::atomic<float> gGlVisG(1.0f); std::atomic<float> gGlVisB(1.0f);
std::atomic<float> gGlHidR(1.0f); std::atomic<float> gGlHidG(0.0f); std::atomic<float> gGlHidB(0.0f);
std::atomic<bool> gGlShowVisible(true);
std::atomic<bool> gGlShowHidden(true);
std::atomic<int> gGlAlpha(100);
std::atomic<bool> gGlRainbow(false);
std::atomic<bool> gGlPulse(false);
std::atomic<float> gGlOutR(0.0f); std::atomic<float> gGlOutG(0.0f); std::atomic<float> gGlOutB(0.0f);
std::atomic<int> gGlOutlineWidth(8);
std::atomic<bool> gGlNoDepth(false);
std::atomic<int> gGlRainbowSpeed(10);
std::atomic<int> gGlPulseSpeed(10);
static std::mutex gGlShaderMutex;
static std::set<std::string> gGlShaderSeen;
static std::vector<std::string> gGlShaderList;
static const char *kGlShaderDumpPaths[] = {
    "/data/data/com.onebitmonochrome.blacksbbox/cache/gl_shaders.txt",
    "/storage/emulated/0/Android/data/com.onebitmonochrome.blacksbbox/cache/gl_shaders.txt",
    "/storage/emulated/0/Download/injectarm_gl_shaders.txt"
};

static void saveGlShaderListLocked() {
    for (const char *path : kGlShaderDumpPaths) {
        std::ofstream f(path, std::ios::trunc);
        if (!f.is_open()) continue;
        for (const std::string &name : gGlShaderList) {
            f << name << '\n';
        }
        f.close();
    }
}

static void loadGlShaderListLocked() {
    if (!gGlShaderList.empty()) return;
    for (const char *path : kGlShaderDumpPaths) {
        std::ifstream f(path);
        if (!f.is_open()) continue;
        std::string line;
        while (std::getline(f, line)) {
            if (line.empty()) continue;
            if (gGlShaderSeen.insert(line).second) {
                gGlShaderList.push_back(line);
            }
        }
        if (!gGlShaderList.empty()) break;
    }
}

static void (*orig_glDrawElements)(GLenum mode, GLsizei count, GLenum type, const void *indices) = nullptr;
static void (*orig_glDrawArrays)(GLenum mode, GLint first, GLsizei count) = nullptr;
static GLint (*orig_glGetUniformLocation)(GLuint program, const char *name) = nullptr;

static std::string glShaderName() {
    int index = gGlShader.load();
    if (index <= 0) return std::string();
    std::lock_guard<std::mutex> lock(gGlShaderMutex);
    size_t pos = static_cast<size_t>(index - 1);
    if (pos >= gGlShaderList.size()) return std::string();
    return gGlShaderList[pos];
}

static int glEffectiveStyle() {
    int style = gGlMode.load();
    if (style > 0) return style - 1;
    if (gGlWireframe.load()) return 1;
    if (gGlOutline.load()) return 2;
    if (gGlChams.load()) return 0;
    return -1;
}

static bool glChamsActive() {
    return glEffectiveStyle() >= 0;
}

static float glTimeSeconds() {
    return static_cast<float>(std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count()) / 1000.0f;
}

static void glHueToRgb(float hue, float &r, float &g, float &b) {
    float h = std::fmod(hue, 360.0f) / 60.0f;
    int i = static_cast<int>(h);
    float f = h - i;
    float q = 1.0f - f;
    switch (i % 6) {
        case 0: r = 1; g = f; b = 0; break;
        case 1: r = q; g = 1; b = 0; break;
        case 2: r = 0; g = 1; b = f; break;
        case 3: r = 0; g = q; b = 1; break;
        case 4: r = f; g = 0; b = 1; break;
        default: r = 1; g = 0; b = q; break;
    }
}

static void glPickColor(bool hidden, float &r, float &g, float &b, float &a) {
    if (gGlRainbow.load() || gChamsRainbow.load() || gRainbowEsp.load()) {
        int periodMs = std::max(1, 20000 / std::max(1, gGlRainbowSpeed.load()));
        float hue = std::fmod(glTimeSeconds() * 1000.0f, static_cast<float>(periodMs)) / static_cast<float>(periodMs) * 360.0f;
        glHueToRgb(hue, r, g, b);
        if (hidden) {
            float rr = r; r = b; b = rr;
        }
    } else if (hidden) {
        r = gGlHidR.load(); g = gGlHidG.load(); b = gGlHidB.load();
    } else {
        r = gGlVisR.load(); g = gGlVisG.load(); b = gGlVisB.load();
    }
    a = static_cast<float>(std::max(10, std::min(100, gGlAlpha.load()))) / 100.0f;
    if (gGlPulse.load()) {
        int periodMs = std::max(1, 10000 / std::max(1, gGlPulseSpeed.load()));
        float phase = std::fmod(glTimeSeconds() * 1000.0f, static_cast<float>(periodMs)) / static_cast<float>(periodMs);
        a *= 0.6f + 0.4f * (0.5f + 0.5f * sinf(phase * 6.2831853f));
    }
}

struct GlStateGuard {
    GLboolean blend, depthTest, cull, colorMask[4];
    GLint blendSrc, blendDst, blendSrcA, blendDstA, cullMode, depthFunc;
    GLfloat lineWidth, blendColor[4];

    GlStateGuard() {
        blend = glIsEnabled(GL_BLEND);
        depthTest = glIsEnabled(GL_DEPTH_TEST);
        cull = glIsEnabled(GL_CULL_FACE);
        glGetBooleanv(GL_COLOR_WRITEMASK, colorMask);
        glGetIntegerv(GL_BLEND_SRC_RGB, &blendSrc);
        glGetIntegerv(GL_BLEND_DST_RGB, &blendDst);
        glGetIntegerv(GL_BLEND_SRC_ALPHA, &blendSrcA);
        glGetIntegerv(GL_BLEND_DST_ALPHA, &blendDstA);
        glGetIntegerv(GL_CULL_FACE_MODE, &cullMode);
        glGetIntegerv(GL_DEPTH_FUNC, &depthFunc);
        glGetFloatv(GL_LINE_WIDTH, &lineWidth);
        glGetFloatv(GL_DEPTH_RANGE, depthNearArray);
        glGetFloatv(GL_BLEND_COLOR, blendColor);
    }

    void restore() {
        glDepthRangef(depthNearArray[0], depthNearArray[1]);
        glBlendColor(blendColor[0], blendColor[1], blendColor[2], blendColor[3]);
        glBlendFuncSeparate(static_cast<GLenum>(blendSrc), static_cast<GLenum>(blendDst),
                            static_cast<GLenum>(blendSrcA), static_cast<GLenum>(blendDstA));
        glLineWidth(lineWidth);
        glDepthFunc(static_cast<GLenum>(depthFunc));
        glCullFace(static_cast<GLenum>(cullMode));
        glColorMask(colorMask[0], colorMask[1], colorMask[2], colorMask[3]);
        if (blend) glEnable(GL_BLEND); else glDisable(GL_BLEND);
        if (depthTest) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
        if (cull) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
    }

private:
    GLfloat depthNearArray[2];
};

static bool glCurrentProgramHasShader() {
    if (orig_glGetUniformLocation == nullptr) return false;
    GLint currProgram = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &currProgram);
    if (currProgram == 0) return false;
    std::string name = glShaderName();
    if (!name.empty()) {
        return orig_glGetUniformLocation(static_cast<GLuint>(currProgram), name.c_str()) != -1;
    }
    static const char *autoNames[] = {"_BumpMap", "_MainTex", "_BaseMap", "_Color"};
    for (const char *autoName : autoNames) {
        if (orig_glGetUniformLocation(static_cast<GLuint>(currProgram), autoName) != -1) return true;
    }
    return false;
}

static void applyGlChamsCommon(GLenum mode, GLsizei count, bool drawElements, GLenum type, const void *indices, GLint first) {
    if (!glChamsActive()) return;
    if (mode != GL_TRIANGLES || count < 500) return;
    if (!glCurrentProgramHasShader()) return;

    int style = glEffectiveStyle();
    float width = static_cast<float>(std::max(1, gGlWidth.load()));
    float outWidth = static_cast<float>(std::max(1, gGlOutlineWidth.load()));
    float or_ = gGlOutR.load(), og_ = gGlOutG.load(), ob_ = gGlOutB.load();

    GlStateGuard state;
    glEnable(GL_BLEND);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    if (gGlNoDepth.load()) glDisable(GL_DEPTH_TEST);

    auto draw = [&]() {
        if (drawElements) {
            if (orig_glDrawElements) orig_glDrawElements(mode, count, type, indices);
        } else {
            if (orig_glDrawArrays) orig_glDrawArrays(mode, first, count);
        }
    };
    auto drawLines = [&](GLenum lineMode, float lw) {
        glLineWidth(lw);
        if (drawElements) {
            if (orig_glDrawElements) orig_glDrawElements(lineMode, count, type, indices);
        } else {
            if (orig_glDrawArrays) orig_glDrawArrays(lineMode, first, count);
        }
    };

    auto drawPass = [&](bool hidden) {
        float r = 0, g = 1, b = 0, a = 1;
        glPickColor(hidden, r, g, b, a);
        glDepthRangef(gChamsWalls.load() ? (hidden ? 1.0f : 0.0f) : 0.0f,
                      gChamsWalls.load() ? (hidden ? 0.0f : 1.0f) : 1.0f);

        switch (style) {
            case 1:
                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                glBlendColor(r, g, b, a);
                drawLines(GL_LINE_LOOP, width);
                break;
            case 2:
                glBlendFuncSeparate(GL_CONSTANT_COLOR, GL_CONSTANT_ALPHA, GL_ONE, GL_ZERO);
                glBlendColor(or_, og_, ob_, 1.0f);
                drawLines(GL_LINES, outWidth + 6.0f);
                glBlendFunc(GL_CONSTANT_ALPHA, GL_CONSTANT_COLOR);
                glBlendColor(r, g, b, a);
                draw();
                break;
            case 3:
                glBlendFunc(GL_ONE, GL_ONE);
                glBlendColor(r * a, g * a, b * a, 1.0f);
                draw();
                glBlendColor(r, g, b, a);
                drawLines(GL_LINE_LOOP, width + 1.0f);
                break;
            case 4:
                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                glBlendColor(r, g, b, a);
                draw();
                glBlendColor(1.0f - r, 1.0f - g, 1.0f - b, std::min(1.0f, a + 0.2f));
                drawLines(GL_LINE_LOOP, std::max(1.0f, width * 0.5f));
                break;
            case 5:
                glBlendFunc(GL_ONE, GL_ONE);
                glBlendColor(r * a * 0.5f, g * a * 0.5f, b * a * 0.5f, 1.0f);
                draw();
                glBlendColor(r, g, b, a);
                drawLines(GL_LINE_LOOP, width + 2.0f);
                break;
            case 6:
                glEnable(GL_CULL_FACE);
                glCullFace(GL_FRONT);
                glBlendFunc(GL_CONSTANT_ALPHA, GL_CONSTANT_COLOR);
                glBlendColor(r, g, b, a);
                draw();
                glCullFace(static_cast<GLenum>(state.cullMode));
                if (!state.cull) glDisable(GL_CULL_FACE);
                break;
            case 7:
                glBlendFuncSeparate(GL_CONSTANT_COLOR, GL_CONSTANT_ALPHA, GL_ONE, GL_ZERO);
                glBlendColor(or_, og_, ob_, 1.0f);
                drawLines(GL_LINES, outWidth + 10.0f);
                drawLines(GL_LINES, outWidth);
                glBlendFunc(GL_CONSTANT_ALPHA, GL_CONSTANT_COLOR);
                glBlendColor(r, g, b, a);
                draw();
                break;
            default:
                glBlendFunc(GL_CONSTANT_ALPHA, GL_CONSTANT_COLOR);
                glBlendColor(r, g, b, a);
                draw();
                break;
        }
    };

    if (gGlShowHidden.load()) drawPass(true);
    if (gGlShowVisible.load()) drawPass(false);
    state.restore();
}

static GLint hooked_glGetUniformLocation(GLuint program, const char *name) {
    if (orig_glGetUniformLocation == nullptr) return -1;
    if (gGlDumpShaders.load() && name != nullptr && name[0] != '\0') {
        bool inserted = false;
        bool addedToList = false;
        {
            std::lock_guard<std::mutex> lock(gGlShaderMutex);
            std::string uniform(name);
            inserted = gGlShaderSeen.insert(uniform).second;
            if (inserted && uniform[0] == '_' && uniform.find('[') == std::string::npos &&
                uniform.size() > 3 && uniform.compare(uniform.size() - 3, 3, "_ST") != 0 &&
                uniform.compare(0, 11, "_WorldSpace") != 0) {
                gGlShaderList.push_back(uniform);
                addedToList = true;
                saveGlShaderListLocked();
            }
        }
        if (inserted) {
            FBLOG("GL shader uniform: %s%s", name, addedToList ? " [list]" : "");
        }
    }
    return orig_glGetUniformLocation(program, name);
}

static void hooked_glDrawElements(GLenum mode, GLsizei count, GLenum type, const void *indices) {
    if (orig_glDrawElements == nullptr) return;
    orig_glDrawElements(mode, count, type, indices);
    applyGlChamsCommon(mode, count, true, type, indices, 0);
}

static void hooked_glDrawArrays(GLenum mode, GLint first, GLsizei count) {
    if (orig_glDrawArrays == nullptr) return;
    orig_glDrawArrays(mode, first, count);
    applyGlChamsCommon(mode, count, false, GL_UNSIGNED_SHORT, nullptr, first);
}

static void installGlChamsHooks() {
    if (gGlHooked.load()) return;
    void *handle = dlopen("libGLESv2.so", RTLD_NOW);
    if (handle == nullptr) handle = dlopen("libGLESv2.so", RTLD_LAZY);
    if (handle == nullptr) {
        gGlHooked.store(false);
        return;
    }
    void *pGetUniform = dlsym(handle, "glGetUniformLocation");
    void *pDrawElements = dlsym(handle, "glDrawElements");
    void *pDrawArrays = dlsym(handle, "glDrawArrays");
    bool ok = true;
    if (pGetUniform != nullptr) {
        ok &= DobbyHook(pGetUniform, reinterpret_cast<void *>(hooked_glGetUniformLocation),
                        reinterpret_cast<void **>(&orig_glGetUniformLocation)) == 0;
    }
    if (pDrawElements != nullptr) {
        ok &= DobbyHook(pDrawElements, reinterpret_cast<void *>(hooked_glDrawElements),
                        reinterpret_cast<void **>(&orig_glDrawElements)) == 0;
    }
    if (pDrawArrays != nullptr) {
        ok &= DobbyHook(pDrawArrays, reinterpret_cast<void *>(hooked_glDrawArrays),
                        reinterpret_cast<void **>(&orig_glDrawArrays)) == 0;
    }
    FBLOG("GL chams hooks installed getUniform=%p drawElements=%p drawArrays=%p ok=%d",
          pGetUniform, pDrawElements, pDrawArrays, ok ? 1 : 0);
    if (ok && (orig_glDrawElements != nullptr || orig_glDrawArrays != nullptr)) {
        gGlHooked.store(true);
    }
}

struct Vec3 {
    float x;
    float y;
    float z;
};

struct Quat {
    float x;
    float y;
    float z;
    float w;
};

struct FeatureColor {
    float r;
    float g;
    float b;
    float a;
};

std::mutex gEntityMutex;
std::vector<void *> gPlayerList;
std::vector<void *> gEnemyEntities;
std::atomic<void *> gLocalPlayer(nullptr);
std::atomic<void *> gLocalCharacterController(nullptr);
std::atomic<bool> gWasUnderground(false);
std::atomic<float> gSavedGroundY(0.0f);
JavaVM *gVm = nullptr;

std::vector<void *> snapshotPlayers() {
    std::lock_guard<std::mutex> lock(gEntityMutex);
    return gPlayerList;
}

std::vector<void *> snapshotEnemies() {
    std::lock_guard<std::mutex> lock(gEntityMutex);
    return gEnemyEntities;
}

void resetUndergroundState() {
    gWasUnderground.store(false);
    gSavedGroundY.store(0.0f);
    gLocalCharacterController.store(nullptr);
}

const MethodInfo *miIsLocalPlayer = nullptr;
const MethodInfo *miGetMainCamera = nullptr;
const MethodInfo *miGetComponentTransform = nullptr;
const MethodInfo *miGetTransformPosition = nullptr;
const MethodInfo *miSetTransformPosition = nullptr;
const MethodInfo *miSetTransformRotation = nullptr;
const MethodInfo *miGetTransformRotation = nullptr;
const MethodInfo *miGetLocalScale = nullptr;
const MethodInfo *miSetLocalScale = nullptr;
const MethodInfo *miLookRotation = nullptr;
const MethodInfo *miWorldToScreenPoint = nullptr;
const MethodInfo *miGetScreenWidth = nullptr;
const MethodInfo *miGetScreenHeight = nullptr;
const MethodInfo *miGlPushMatrix = nullptr;
const MethodInfo *miGlPopMatrix = nullptr;
const MethodInfo *miGlLoadPixelMatrix = nullptr;
const MethodInfo *miGlColor = nullptr;
const MethodInfo *miGlBegin = nullptr;
const MethodInfo *miGlVertex3 = nullptr;
const MethodInfo *miGlEnd = nullptr;
const MethodInfo *miSetDetectCollisions = nullptr;
const MethodInfo *miCreateShot = nullptr;
const MethodInfo *miSetCameraClearFlags = nullptr;
const MethodInfo *miSetCameraBackgroundColor = nullptr;
const MethodInfo *miLinecast = nullptr;
size_t fieldPlayerControllerOffset = static_cast<size_t>(-1);
size_t fieldHealthOffset = static_cast<size_t>(-1);
size_t fieldMaxHealthOffset = static_cast<size_t>(-1);
size_t fieldEnemyHealthOffset = static_cast<size_t>(-1);
size_t fieldEnemyMaxHealthOffset = static_cast<size_t>(-1);
size_t fieldPawnDeadOffset = static_cast<size_t>(-1);
size_t fieldNextRespawnOffset = static_cast<size_t>(-1);
size_t fieldTeamOffset = static_cast<size_t>(-1);
size_t fieldCameraCompOffset = static_cast<size_t>(-1);

std::atomic<bool> gIl2CppReady(false);
std::atomic<bool> gFunctionsResolved(false);
std::atomic<bool> gInstallerStarted(false);
std::atomic<uint64_t> gPendingHooks(0);
std::atomic<uint64_t> gInstalledHooks(0);
std::mutex gHookMutex;
std::chrono::steady_clock::time_point gLastAutoFire{};
struct WeaponBackup {
    int32_t clip;
    int32_t reserve;
    float fireA;
    float fireB;
    float reload;
    float spreadA;
    float spreadB;
    float recoilZ;
    bool silenced;
    short baseDamage;
    short currentDamage;
    char recoil[24];
    char spread[24];
    char spreadExtra[24];
};
struct LocalBackup {
    float fallA;
    float fallB;
    float spread;
    float respawn;
};
std::mutex gBackupMutex;
std::unordered_map<void *, WeaponBackup> gWeaponBackups;
std::unordered_map<void *, LocalBackup> gLocalBackups;

bool (*isLocalPlayer)(void *, const MethodInfo *) = nullptr;
void *(*getMainCamera)(const MethodInfo *) = nullptr;
void *(*getComponentTransform)(void *component, const MethodInfo *) = nullptr;
Vec3 (*getTransformPosition)(void *transform, const MethodInfo *) = nullptr;
void (*setTransformPosition)(void *transform, Vec3 position, const MethodInfo *) = nullptr;
void (*setTransformRotation)(void *transform, Quat rotation, const MethodInfo *) = nullptr;
Quat (*getTransformRotation)(void *transform, const MethodInfo *) = nullptr;
Vec3 (*getLocalScale)(void *transform, const MethodInfo *) = nullptr;
void (*setLocalScale)(void *transform, Vec3 scale, const MethodInfo *) = nullptr;
Quat (*lookRotation)(Vec3 forward, const MethodInfo *) = nullptr;
Vec3 (*worldToScreenPoint)(void *camera, Vec3 position, const MethodInfo *) = nullptr;
int (*getScreenWidth)(const MethodInfo *) = nullptr;
int (*getScreenHeight)(const MethodInfo *) = nullptr;
void (*glPushMatrix)(const MethodInfo *) = nullptr;
void (*glPopMatrix)(const MethodInfo *) = nullptr;
void (*glLoadPixelMatrix)(float left, float right, float bottom, float top, const MethodInfo *) = nullptr;
void (*glColor)(FeatureColor color, const MethodInfo *) = nullptr;
void (*glBegin)(int mode, const MethodInfo *) = nullptr;
void (*glVertex3)(float x, float y, float z, const MethodInfo *) = nullptr;
void (*glEnd)(const MethodInfo *) = nullptr;
void (*setDetectCollisions)(void *controller, bool value, const MethodInfo *) = nullptr;
void (*createShot)(void *player, Vec3 origin, Vec3 direction, int numWeapon, const MethodInfo *) = nullptr;
void createShotHook(void *player, Vec3 origin, Vec3 direction, int numWeapon, const MethodInfo *method);
float cameraGetFieldOfView(void *camera, const MethodInfo *method);
bool (*linecast)(Vec3 from, Vec3 to, int layerMask, const MethodInfo *) = nullptr;
void (*setCameraClearFlags)(void *camera, int flags, const MethodInfo *) = nullptr;
void (*setCameraBackgroundColor)(void *camera, FeatureColor color, const MethodInfo *) = nullptr;

void *(*shaderFind)(Il2CppString *name, const MethodInfo *) = nullptr;
void (*materialCtor)(void *material, void *shader, const MethodInfo *) = nullptr;
void (*materialSetColor)(void *material, Il2CppString *name, FeatureColor color, const MethodInfo *) = nullptr;
void (*materialSetInt)(void *material, Il2CppString *name, int value, const MethodInfo *) = nullptr;
void (*rendererSetMaterial)(void *renderer, void *material, const MethodInfo *) = nullptr;
void (*rendererSetSharedMaterial)(void *renderer, void *material, const MethodInfo *) = nullptr;
void *(*rendererGetMaterial)(void *renderer, const MethodInfo *) = nullptr;
const MethodInfo *miShaderFind = nullptr;
const MethodInfo *miMaterialCtor = nullptr;
const MethodInfo *miMaterialSetColor = nullptr;
const MethodInfo *miMaterialSetInt = nullptr;
const MethodInfo *miRendererSetMaterial = nullptr;
const MethodInfo *miRendererSetSharedMaterial = nullptr;
const MethodInfo *miRendererGetMaterial = nullptr;
size_t fieldSkinOffset = static_cast<size_t>(-1);
size_t fieldHeadOffset = static_cast<size_t>(-1);
void *gHologramMaterial = nullptr;
std::mutex gRestoreMutex;
std::unordered_map<void *, void *> gOriginalRendererMaterials;
FeatureColor gHologramColor{0.0f, 0.0f, 0.0f, 0.0f};
int gHologramStyle = -1;
int gHologramGlow = -1;
void *gPlayerScriptClass = nullptr;

void *addrPlayerStart = nullptr;
void *addrPlayerUpdate = nullptr;
void *addrLocalUpdate = nullptr;
void *addrWeaponUpdate = nullptr;
void *addrPlayerLateUpdate = nullptr;
void *addrPlayerSerialize = nullptr;
void *addrEnemyLateUpdate = nullptr;
void *addrBotUpdate = nullptr;
void *addrFindObjectsOfType = nullptr;
const MethodInfo *miFindObjectsOfType = nullptr;
void *klassPlayerScript = nullptr;
void *klassEnemyScript = nullptr;
void *addrFireOnPostRender = nullptr;
void *addrCCMove = nullptr;
void *addrCCGrounded = nullptr;
void *addrGetPlayerName = nullptr;
const MethodInfo *miGetPlayerName = nullptr;
const MethodInfo *miGetMaxHealth = nullptr;
void *addrInjectionStart = nullptr;
void *addrInjectionDetected = nullptr;
void *addrInjectionAssemblyLoaded = nullptr;
void *addrInjectionFind = nullptr;
void *addrAssemblyAllowed = nullptr;
void *addrAssemblyHash = nullptr;
void *addrObscuredStart = nullptr;
void *addrObscuredDetected = nullptr;
void *addrSpeedStart = nullptr;
void *addrWallStart = nullptr;
void *addrWallInit = nullptr;
void *addrWallDetect = nullptr;
void *addrAcmSlow = nullptr;
void *addrAcmMy = nullptr;
void *addrAcmStatic = nullptr;
void *addrAcmPrepare = nullptr;
void *addrBanned = nullptr;
void *addrSkin = nullptr;
void *addrCreateShotHook = nullptr;
void *addrCameraGetFieldOfView = nullptr;
void *addrApplyDamage = nullptr;
void *addrDie = nullptr;
void *addrGetNewSpeed = nullptr;
void *addrDamageMul = nullptr;

int (*getPlayerMaxHealth)(void *instance, const MethodInfo *) = nullptr;
void (*oldApplyDamage)(void *instance, int amount, const MethodInfo *) = nullptr;
void (*oldDie)(void *instance, int idKiller, int myPoints, bool isHeadshot, short weaponType, short damage, const MethodInfo *) = nullptr;
float (*oldGetNewSpeed)(void *instance, float speed, const MethodInfo *) = nullptr;
float (*oldGetDamageMul)(void *instance, const MethodInfo *) = nullptr;
void (*oldPlayerStart)(void *instance, const MethodInfo *) = nullptr;
void (*oldLocalUpdate)(void *instance, const MethodInfo *) = nullptr;
void (*oldPlayerUpdate)(void *instance, const MethodInfo *) = nullptr;
void (*oldPlayerLateUpdate)(void *instance, const MethodInfo *) = nullptr;
struct PhotonMessageInfoLayout {
    int32_t timeInt;
    int32_t pad;
    void *sender;
    void *photonView;
};
void (*oldPlayerSerialize)(void *instance, void *stream, PhotonMessageInfoLayout info, const MethodInfo *method) = nullptr;
void (*oldEnemyLateUpdate)(void *instance, const MethodInfo *) = nullptr;
void (*oldBotUpdate)(void *instance, const MethodInfo *) = nullptr;
void (*oldFireOnPostRender)(void *camera, const MethodInfo *) = nullptr;
void (*oldWeaponUpdate)(void *instance, const MethodInfo *) = nullptr;
void (*oldCCMove)(void *controller, Vec3 motion, const MethodInfo *) = nullptr;
bool (*oldCCGrounded)(void *controller, const MethodInfo *) = nullptr;
void (*oldCreateShotHook)(void *player, Vec3 origin, Vec3 direction, int numWeapon, const MethodInfo *) = nullptr;
float (*oldCameraGetFieldOfView)(void *camera, const MethodInfo *) = nullptr;

void (*oldInjectionStart)(void *, void *, const MethodInfo *) = nullptr;
void (*oldInjectionDetected)(void *, const MethodInfo *) = nullptr;
void (*oldInjectionAssemblyLoaded)(void *, void *, void *, const MethodInfo *) = nullptr;
bool (*oldInjectionFind)(void *, const MethodInfo *) = nullptr;
bool (*oldAssemblyAllowed)(void *, void *, const MethodInfo *) = nullptr;
int (*oldAssemblyHash)(void *, void *, const MethodInfo *) = nullptr;
void (*oldObscuredStart)(void *, void *, const MethodInfo *) = nullptr;
void (*oldObscuredDetected)(void *, const MethodInfo *) = nullptr;
void (*oldSpeedStart)(void *, void *, float, unsigned char, int, const MethodInfo *) = nullptr;
void (*oldWallStart)(void *, void *, void *, const MethodInfo *) = nullptr;
void (*oldWallInit)(void *, const MethodInfo *) = nullptr;
void (*oldWallDetect)(void *, const MethodInfo *) = nullptr;
void (*oldacmSlow)(void *, const MethodInfo *) = nullptr;
void (*oldacmMy)(void *, const MethodInfo *) = nullptr;
void (*oldacmStatic)(const MethodInfo *) = nullptr;
void (*oldacmPrepare)(const MethodInfo *) = nullptr;
void (*oldBanned)(void *, int, const MethodInfo *) = nullptr;
bool (*oldSkinHasItem)(void *instance, const MethodInfo *) = nullptr;
std::atomic<bool> gDeviceSpoofInstalled(false);
std::atomic<bool> gJniSpoofInstalled(false);
Il2CppString *(*origSpoofMd5Str)(Il2CppString *, const MethodInfo *) = nullptr;
Il2CppString *(*origSpoofMd5Obj)(void *, bool, const MethodInfo *) = nullptr;
bool (*origSpoofBarkDogEat)(const MethodInfo *) = nullptr;
jmethodID gMidGetString = nullptr;
jmethodID gMidGetDeviceId = nullptr;
jmethodID gMidGetImei0 = nullptr;
jmethodID gMidGetImei1 = nullptr;
jmethodID gMidGetMeid = nullptr;
jmethodID gMidGetGaid = nullptr;
using CallObjectVFn = jobject (*)(JNIEnv *, jobject, jmethodID, va_list);
using CallStaticVFn = jobject (*)(JNIEnv *, jclass, jmethodID, va_list);
CallObjectVFn gOrigCallObjectV = nullptr;
CallStaticVFn gOrigCallStaticV = nullptr;

void playerStart(void *instance, const MethodInfo *method);
void playerUpdate(void *instance, const MethodInfo *method);
void localUpdate(void *instance, const MethodInfo *method);
void weaponUpdate(void *instance, const MethodInfo *method);
void playerLateUpdate(void *instance, const MethodInfo *method);
void playerSerialize(void *instance, void *stream, PhotonMessageInfoLayout info, const MethodInfo *method);
void enemyLateUpdate(void *instance, const MethodInfo *method);
void botUpdate(void *instance, const MethodInfo *method);
void fireOnPostRender(void *camera, const MethodInfo *method);
void ccMove(void *controller, Vec3 motion, const MethodInfo *method);
bool ccGrounded(void *controller, const MethodInfo *method);
void applyDamage(void *instance, int amount, const MethodInfo *method);
void die(void *instance, int idKiller, int myPoints, bool isHeadshot, short weaponType, short damage, const MethodInfo *method);
float getNewSpeed(void *instance, float speed, const MethodInfo *method);
float getDamageMul(void *instance, const MethodInfo *method);
void acInjectionStart(void *t, void *cb, const MethodInfo *method);
void acInjectionDetected(void *t, const MethodInfo *method);
void acInjectionAssemblyLoaded(void *t, void *s, void *a, const MethodInfo *method);
bool acInjectionFind(void *t, const MethodInfo *method);
bool acAssemblyAllowed(void *t, void *a, const MethodInfo *method);
int acAssemblyHash(void *t, void *a, const MethodInfo *method);
void acObscuredStart(void *t, void *cb, const MethodInfo *method);
void acObscuredDetected(void *t, const MethodInfo *method);
void acSpeedStart(void *t, void *cb, float a, unsigned char b, int c, const MethodInfo *method);
void acWallStart(void *t, void *cb, void *pos, const MethodInfo *method);
void acWallInit(void *t, const MethodInfo *method);
void acWallDetect(void *t, const MethodInfo *method);
void acacmSlow(void *t, const MethodInfo *method);
void acacmMy(void *t, const MethodInfo *method);
void acacmStatic(const MethodInfo *method);
void acacmPrepare(const MethodInfo *method);
void acBanned(void *t, int reason, const MethodInfo *method);
bool acSkinTrue(void *instance, const MethodInfo *method);
Il2CppString *spoofMd5Str(Il2CppString *input, const MethodInfo *method);
Il2CppString *spoofMd5Obj(void *input, bool javaDot, const MethodInfo *method);
bool spoofBarkDogEat(const MethodInfo *method);
void installDeviceSpoofHooks();

struct HookSpec {
    uint64_t bit;
    void **target;
    void *replacement;
    void **original;
};

HookSpec gHookSpecs[] = {
    {kHookPlayerStart, &addrPlayerStart, reinterpret_cast<void *>(playerStart), reinterpret_cast<void **>(&oldPlayerStart)},
    {kHookPlayerUpdate, &addrPlayerUpdate, reinterpret_cast<void *>(playerUpdate), reinterpret_cast<void **>(&oldPlayerUpdate)},
    {kHookLocalUpdate, &addrLocalUpdate, reinterpret_cast<void *>(localUpdate), reinterpret_cast<void **>(&oldLocalUpdate)},
    {kHookWeaponUpdate, &addrWeaponUpdate, reinterpret_cast<void *>(weaponUpdate), reinterpret_cast<void **>(&oldWeaponUpdate)},
    {kHookPlayerLate, &addrPlayerLateUpdate, reinterpret_cast<void *>(playerLateUpdate), reinterpret_cast<void **>(&oldPlayerLateUpdate)},
    {kHookPlayerSerialize, &addrPlayerSerialize, reinterpret_cast<void *>(playerSerialize), reinterpret_cast<void **>(&oldPlayerSerialize)},
    {kHookEnemyLate, &addrEnemyLateUpdate, reinterpret_cast<void *>(enemyLateUpdate), reinterpret_cast<void **>(&oldEnemyLateUpdate)},
    {kHookBot, &addrBotUpdate, reinterpret_cast<void *>(botUpdate), reinterpret_cast<void **>(&oldBotUpdate)},
    {kHookFire, &addrFireOnPostRender, reinterpret_cast<void *>(fireOnPostRender), reinterpret_cast<void **>(&oldFireOnPostRender)},
    {kHookMove, &addrCCMove, reinterpret_cast<void *>(ccMove), reinterpret_cast<void **>(&oldCCMove)},
    {kHookGrounded, &addrCCGrounded, reinterpret_cast<void *>(ccGrounded), reinterpret_cast<void **>(&oldCCGrounded)},
    {kHookDamage, &addrApplyDamage, reinterpret_cast<void *>(applyDamage), reinterpret_cast<void **>(&oldApplyDamage)},
    {kHookDie, &addrDie, reinterpret_cast<void *>(die), reinterpret_cast<void **>(&oldDie)},
    {kHookSpeed, &addrGetNewSpeed, reinterpret_cast<void *>(getNewSpeed), reinterpret_cast<void **>(&oldGetNewSpeed)},
    {kHookDamageMul, &addrDamageMul, reinterpret_cast<void *>(getDamageMul), reinterpret_cast<void **>(&oldGetDamageMul)},
    {kHookAcInjectionStart, &addrInjectionStart, reinterpret_cast<void *>(acInjectionStart), reinterpret_cast<void **>(&oldInjectionStart)},
    {kHookAcInjectionDetected, &addrInjectionDetected, reinterpret_cast<void *>(acInjectionDetected), reinterpret_cast<void **>(&oldInjectionDetected)},
    {kHookAcInjectionAssemblyLoaded, &addrInjectionAssemblyLoaded, reinterpret_cast<void *>(acInjectionAssemblyLoaded), reinterpret_cast<void **>(&oldInjectionAssemblyLoaded)},
    {kHookAcInjectionFind, &addrInjectionFind, reinterpret_cast<void *>(acInjectionFind), reinterpret_cast<void **>(&oldInjectionFind)},
    {kHookAcAssemblyAllowed, &addrAssemblyAllowed, reinterpret_cast<void *>(acAssemblyAllowed), reinterpret_cast<void **>(&oldAssemblyAllowed)},
    {kHookAcAssemblyHash, &addrAssemblyHash, reinterpret_cast<void *>(acAssemblyHash), reinterpret_cast<void **>(&oldAssemblyHash)},
    {kHookAcObscuredStart, &addrObscuredStart, reinterpret_cast<void *>(acObscuredStart), reinterpret_cast<void **>(&oldObscuredStart)},
    {kHookAcObscuredDetected, &addrObscuredDetected, reinterpret_cast<void *>(acObscuredDetected), reinterpret_cast<void **>(&oldObscuredDetected)},
    {kHookAcSpeedStart, &addrSpeedStart, reinterpret_cast<void *>(acSpeedStart), reinterpret_cast<void **>(&oldSpeedStart)},
    {kHookAcWallStart, &addrWallStart, reinterpret_cast<void *>(acWallStart), reinterpret_cast<void **>(&oldWallStart)},
    {kHookAcWallInit, &addrWallInit, reinterpret_cast<void *>(acWallInit), reinterpret_cast<void **>(&oldWallInit)},
    {kHookAcWallDetect, &addrWallDetect, reinterpret_cast<void *>(acWallDetect), reinterpret_cast<void **>(&oldWallDetect)},
    {kHookAcAcmSlow, &addrAcmSlow, reinterpret_cast<void *>(acacmSlow), reinterpret_cast<void **>(&oldacmSlow)},
    {kHookAcAcmMy, &addrAcmMy, reinterpret_cast<void *>(acacmMy), reinterpret_cast<void **>(&oldacmMy)},
    {kHookAcAcmStatic, &addrAcmStatic, reinterpret_cast<void *>(acacmStatic), reinterpret_cast<void **>(&oldacmStatic)},
    {kHookAcAcmPrepare, &addrAcmPrepare, reinterpret_cast<void *>(acacmPrepare), reinterpret_cast<void **>(&oldacmPrepare)},
    {kHookAcBanned, &addrBanned, reinterpret_cast<void *>(acBanned), reinterpret_cast<void **>(&oldBanned)},
    {kHookSkin, &addrSkin, reinterpret_cast<void *>(acSkinTrue), reinterpret_cast<void **>(&oldSkinHasItem)},
    {kHookCreateShot, &addrCreateShotHook, reinterpret_cast<void *>(createShotHook), reinterpret_cast<void **>(&oldCreateShotHook)},
    {kHookCameraFov, &addrCameraGetFieldOfView, reinterpret_cast<void *>(cameraGetFieldOfView), reinterpret_cast<void **>(&oldCameraGetFieldOfView)},
};

void *resolveGame(const char *clazz, const char *name, int args) {
    if (clazz == nullptr || name == nullptr) {
        return nullptr;
    }
    void *address = Il2CppGetMethodOffset(kGameImage, "", clazz, name, args);
    return address;
}

void *resolveCore(const char *clazz, const char *name, int args) {
    if (clazz == nullptr || name == nullptr) {
        return nullptr;
    }
    void *address = Il2CppGetMethodOffset(kCoreImage, "UnityEngine", clazz, name, args);
    if (address == nullptr) {
        address = Il2CppGetMethodOffset(kLegacyCoreImage, "UnityEngine", clazz, name, args);
    }
    return address;
}

void *resolvePhysics(const char *clazz, const char *name, int args) {
    if (clazz == nullptr || name == nullptr) {
        return nullptr;
    }
    void *address = Il2CppGetMethodOffset(kPhysicsImage, "UnityEngine", clazz, name, args);
    if (address == nullptr) {
        address = resolveCore(clazz, name, args);
    }
    return address;
}

void *resolveAc(const char *clazz, const char *name, int args) {
    if (clazz == nullptr || name == nullptr) {
        return nullptr;
    }
    return Il2CppGetMethodOffset(kGameImage, kAcNamespace, clazz, name, args);
}

const MethodInfo *resolveCoreInfo(const char *clazz, const char *name, int args) {
    const MethodInfo *method = Il2CppGetMethodInfo(kCoreImage, "UnityEngine", clazz, name, args);
    if (method == nullptr) {
        method = Il2CppGetMethodInfo(kLegacyCoreImage, "UnityEngine", clazz, name, args);
    }
    return method;
}

const MethodInfo *resolvePhysicsInfo(const char *clazz, const char *name, int args) {
    const MethodInfo *method = Il2CppGetMethodInfo(kPhysicsImage, "UnityEngine", clazz, name, args);
    if (method == nullptr) {
        method = resolveCoreInfo(clazz, name, args);
    }
    return method;
}

void resolveFunctions() {
    if (!gIl2CppReady.load() || gFunctionsResolved.load()) {
        return;
    }

    isLocalPlayer = reinterpret_cast<bool (*)(void *, const MethodInfo *)>(resolveGame("PlayerScript", "get_islocal", 0));
    miIsLocalPlayer = Il2CppGetMethodInfo(kGameImage, "", "PlayerScript", "get_islocal", 0);
    getMainCamera = reinterpret_cast<void *(*)(const MethodInfo *)>(resolveCore("Camera", "get_main", 0));
    miGetMainCamera = resolveCoreInfo("Camera", "get_main", 0);
    getComponentTransform = reinterpret_cast<void *(*)(void *, const MethodInfo *)>(resolveCore("Component", "get_transform", 0));
    miGetComponentTransform = resolveCoreInfo("Component", "get_transform", 0);
    getTransformPosition = reinterpret_cast<Vec3 (*)(void *, const MethodInfo *)>(resolveCore("Transform", "get_position", 0));
    miGetTransformPosition = resolveCoreInfo("Transform", "get_position", 0);
    setTransformPosition = reinterpret_cast<void (*)(void *, Vec3, const MethodInfo *)>(resolveCore("Transform", "set_position", 1));
    miSetTransformPosition = resolveCoreInfo("Transform", "set_position", 1);
    setTransformRotation = reinterpret_cast<void (*)(void *, Quat, const MethodInfo *)>(resolveCore("Transform", "set_rotation", 1));
    miSetTransformRotation = resolveCoreInfo("Transform", "set_rotation", 1);
    getTransformRotation = reinterpret_cast<Quat (*)(void *, const MethodInfo *)>(resolveCore("Transform", "get_rotation", 0));
    miGetTransformRotation = resolveCoreInfo("Transform", "get_rotation", 0);
    getLocalScale = reinterpret_cast<Vec3 (*)(void *, const MethodInfo *)>(resolveCore("Transform", "get_localScale", 0));
    miGetLocalScale = resolveCoreInfo("Transform", "get_localScale", 0);
    setLocalScale = reinterpret_cast<void (*)(void *, Vec3, const MethodInfo *)>(resolveCore("Transform", "set_localScale", 1));
    miSetLocalScale = resolveCoreInfo("Transform", "set_localScale", 1);
    lookRotation = reinterpret_cast<Quat (*)(Vec3, const MethodInfo *)>(resolveCore("Quaternion", "LookRotation", 1));
    miLookRotation = resolveCoreInfo("Quaternion", "LookRotation", 1);
    worldToScreenPoint = reinterpret_cast<Vec3 (*)(void *, Vec3, const MethodInfo *)>(resolveCore("Camera", "WorldToScreenPoint", 1));
    miWorldToScreenPoint = resolveCoreInfo("Camera", "WorldToScreenPoint", 1);
    shaderFind = reinterpret_cast<void *(*)(Il2CppString *, const MethodInfo *)>(resolveCore("Shader", "Find", 1));
    miShaderFind = resolveCoreInfo("Shader", "Find", 1);
    materialCtor = reinterpret_cast<void (*)(void *, void *, const MethodInfo *)>(resolveCore("Material", ".ctor", 1));
    miMaterialCtor = resolveCoreInfo("Material", ".ctor", 1);
    materialSetColor = reinterpret_cast<void (*)(void *, Il2CppString *, FeatureColor, const MethodInfo *)>(resolveCore("Material", "SetColor", 2));
    miMaterialSetColor = resolveCoreInfo("Material", "SetColor", 2);
    materialSetInt = reinterpret_cast<void (*)(void *, Il2CppString *, int, const MethodInfo *)>(resolveCore("Material", "SetInt", 2));
    miMaterialSetInt = resolveCoreInfo("Material", "SetInt", 2);
    rendererSetMaterial = reinterpret_cast<void (*)(void *, void *, const MethodInfo *)>(resolveCore("Renderer", "set_material", 1));
    miRendererSetMaterial = resolveCoreInfo("Renderer", "set_material", 1);
    rendererSetSharedMaterial = reinterpret_cast<void (*)(void *, void *, const MethodInfo *)>(resolveCore("Renderer", "set_sharedMaterial", 1));
    miRendererSetSharedMaterial = resolveCoreInfo("Renderer", "set_sharedMaterial", 1);
    rendererGetMaterial = reinterpret_cast<void *(*)(void *, const MethodInfo *)>(resolveCore("Renderer", "get_material", 0));
    miRendererGetMaterial = resolveCoreInfo("Renderer", "get_material", 0);
    {
        const char *skinNames[] = {"skin", "_skin", "Skin", "m_skin", "skinRenderer", "SkinRenderer", "m_SkinRenderer"};
        for (const char *skinName : skinNames) {
            size_t resolved = Il2CppGetFieldOffset(kGameImage, "", "PlayerScript", skinName);
            if (resolved != static_cast<size_t>(-1)) {
                fieldSkinOffset = resolved;
                break;
            }
        }
        const char *headNames[] = {"head", "_head", "Head", "m_head", "headRenderer", "HeadRenderer", "m_HeadRenderer"};
        for (const char *headName : headNames) {
            size_t resolved = Il2CppGetFieldOffset(kGameImage, "", "PlayerScript", headName);
            if (resolved != static_cast<size_t>(-1)) {
                fieldHeadOffset = resolved;
                break;
            }
        }
    }
    gPlayerScriptClass = Il2CppGetClassType(kGameImage, "", "PlayerScript");
    FBLOG("chams resolve shader=%p ctor=%p setColor=%p setInt=%p setMat=%p skinOff=%zx headOff=%zx psCls=%p",
          shaderFind, materialCtor, materialSetColor, materialSetInt, rendererSetMaterial, fieldSkinOffset, fieldHeadOffset,
          gPlayerScriptClass);
    getScreenWidth = reinterpret_cast<int (*)(const MethodInfo *)>(resolveCore("Screen", "get_width", 0));
    miGetScreenWidth = resolveCoreInfo("Screen", "get_width", 0);
    getScreenHeight = reinterpret_cast<int (*)(const MethodInfo *)>(resolveCore("Screen", "get_height", 0));
    miGetScreenHeight = resolveCoreInfo("Screen", "get_height", 0);
    glPushMatrix = reinterpret_cast<void (*)(const MethodInfo *)>(resolveCore("GL", "PushMatrix", 0));
    miGlPushMatrix = resolveCoreInfo("GL", "PushMatrix", 0);
    glPopMatrix = reinterpret_cast<void (*)(const MethodInfo *)>(resolveCore("GL", "PopMatrix", 0));
    miGlPopMatrix = resolveCoreInfo("GL", "PopMatrix", 0);
    glLoadPixelMatrix = reinterpret_cast<void (*)(float, float, float, float, const MethodInfo *)>(resolveCore("GL", "LoadPixelMatrix", 4));
    miGlLoadPixelMatrix = resolveCoreInfo("GL", "LoadPixelMatrix", 4);
    glColor = reinterpret_cast<void (*)(FeatureColor, const MethodInfo *)>(resolveCore("GL", "Color", 1));
    miGlColor = resolveCoreInfo("GL", "Color", 1);
    glBegin = reinterpret_cast<void (*)(int, const MethodInfo *)>(resolveCore("GL", "Begin", 1));
    miGlBegin = resolveCoreInfo("GL", "Begin", 1);
    glVertex3 = reinterpret_cast<void (*)(float, float, float, const MethodInfo *)>(resolveCore("GL", "Vertex3", 3));
    miGlVertex3 = resolveCoreInfo("GL", "Vertex3", 3);
    glEnd = reinterpret_cast<void (*)(const MethodInfo *)>(resolveCore("GL", "End", 0));
    miGlEnd = resolveCoreInfo("GL", "End", 0);
    setDetectCollisions = reinterpret_cast<void (*)(void *, bool, const MethodInfo *)>(resolvePhysics("CharacterController", "set_detectCollisions", 1));
    miSetDetectCollisions = resolvePhysicsInfo("CharacterController", "set_detectCollisions", 1);
    createShot = reinterpret_cast<void (*)(void *, Vec3, Vec3, int, const MethodInfo *)>(resolveGame("PlayerScript", "CreateShot", 3));
    miCreateShot = Il2CppGetMethodInfo(kGameImage, "", "PlayerScript", "CreateShot", 3);
    linecast = reinterpret_cast<bool (*)(Vec3, Vec3, int, const MethodInfo *)>(resolvePhysics("Physics", "Linecast", 3));
    miLinecast = resolvePhysicsInfo("Physics", "Linecast", 3);
    setCameraClearFlags = reinterpret_cast<void (*)(void *, int, const MethodInfo *)>(resolveCore("Camera", "set_clearFlags", 1));
    miSetCameraClearFlags = resolveCoreInfo("Camera", "set_clearFlags", 1);
    setCameraBackgroundColor = reinterpret_cast<void (*)(void *, FeatureColor, const MethodInfo *)>(resolveCore("Camera", "set_backgroundColor", 1));
    miSetCameraBackgroundColor = resolveCoreInfo("Camera", "set_backgroundColor", 1);
    const char *controllerNames[] = {"controller", "_controller", "characterController", "m_Controller", "mController"};
    for (const char *controllerName : controllerNames) {
        size_t resolvedControllerOffset = Il2CppGetFieldOffset(kGameImage, "", "PlayerScript", controllerName);
        if (resolvedControllerOffset != static_cast<size_t>(-1)) {
            fieldPlayerControllerOffset = resolvedControllerOffset;
            break;
        }
    }

    addrPlayerStart = resolveGame("PlayerScript", "Start", 0);
    addrPlayerUpdate = resolveGame("PlayerScript", "Update", 0);
    addrLocalUpdate = resolveGame("PlayerScript", "LocalUpdate", 0);
    addrWeaponUpdate = resolveGame("WeaponScript", "Update", 0);
    addrPlayerLateUpdate = resolveGame("PlayerScript", "LateUpdate", 0);
    addrPlayerSerialize = resolveGame("PlayerScript", "OnPhotonSerializeView", 2);
    addrEnemyLateUpdate = resolveGame("EnemyScript", "LateUpdate", 0);
    addrBotUpdate = resolveGame("BotScript", "Update", 0);
    addrFindObjectsOfType = resolveCore("Object", "FindObjectsOfType", 1);
    miFindObjectsOfType = resolveCoreInfo("Object", "FindObjectsOfType", 1);
    klassPlayerScript = Il2CppGetClassType(kGameImage, "", "PlayerScript");
    klassEnemyScript = Il2CppGetClassType(kGameImage, "", "EnemyScript");
    FBLOG("scene enum find=%p info=%p psClass=%p enemyClass=%p serialize=%p",
          addrFindObjectsOfType, miFindObjectsOfType, klassPlayerScript, klassEnemyScript, addrPlayerSerialize);
    addrFireOnPostRender = resolveCore("Camera", "FireOnPostRender", 1);
    addrCameraGetFieldOfView = resolveCore("Camera", "get_fieldOfView", 0);
    addrCCMove = resolvePhysics("CharacterController", "Move", 1);
    addrCCGrounded = resolvePhysics("CharacterController", "get_isGrounded", 0);
    addrGetPlayerName = resolveGame("PlayerScript", "get_playerName", 0);
    miGetPlayerName = Il2CppGetMethodInfo(kGameImage, "", "PlayerScript", "get_playerName", 0);
    miGetMaxHealth = Il2CppGetMethodInfo(kGameImage, "", "PlayerScript", "get_maxHealth", 0);
    getPlayerMaxHealth = reinterpret_cast<int (*)(void *, const MethodInfo *)>(resolveGame("PlayerScript", "get_maxHealth", 0));
    addrCreateShotHook = resolveGame("PlayerScript", "CreateShot", 3);
    addrApplyDamage = resolveGame("PlayerScript", "ApplyDamage", 1);
    addrDie = resolveGame("PlayerScript", "Die", 5);
    addrGetNewSpeed = resolveGame("PlayerScript", "GetNewSpeed", 1);
    addrDamageMul = resolveGame("PlayerScript", "get_getDamageMul", 0);

    size_t resolvedDeadOffset = Il2CppGetFieldOffset(kGameImage, "kube", "Pawn", "dead");
    if (resolvedDeadOffset != static_cast<size_t>(-1)) {
        fieldPawnDeadOffset = resolvedDeadOffset;
    }
    const char *respawnNames[] = {"_nextRespawnTime", "nextRespawnTime", "respawnTime", "_respawnTime"};
    for (const char *name : respawnNames) {
        size_t resolved = Il2CppGetFieldOffset(kGameImage, "", "PlayerScript", name);
        if (resolved != static_cast<size_t>(-1)) {
            fieldNextRespawnOffset = resolved;
            break;
        }
    }
    const char *teamNames[] = {"team", "_team", "teamId", "_teamId", "myTeam"};
    for (const char *name : teamNames) {
        size_t resolved = Il2CppGetFieldOffset(kGameImage, "", "PlayerScript", name);
        if (resolved != static_cast<size_t>(-1)) {
            fieldTeamOffset = resolved;
            break;
        }
    }
    const char *camCompNames[] = {"camera", "_camera", "cam", "mainCamera", "cameraComponent", "cameraComp"};
    for (const char *name : camCompNames) {
        size_t resolved = Il2CppGetFieldOffset(kGameImage, "", "PlayerScript", name);
        if (resolved != static_cast<size_t>(-1)) {
            fieldCameraCompOffset = resolved;
            break;
        }
    }
    const char *healthNames[] = {"health", "_health", "Health", "m_Health", "currentHealth", "curHealth"};
    for (const char *healthName : healthNames) {
        size_t resolved = Il2CppGetFieldOffset(kGameImage, "", "PlayerScript", healthName);
        if (resolved != static_cast<size_t>(-1)) {
            fieldHealthOffset = resolved;
            break;
        }
    }
    const char *maxHealthNames[] = {"maxHealth", "_maxHealth", "MaxHealth", "m_MaxHealth", "maximumHealth"};
    for (const char *maxHealthName : maxHealthNames) {
        size_t resolved = Il2CppGetFieldOffset(kGameImage, "", "PlayerScript", maxHealthName);
        if (resolved != static_cast<size_t>(-1)) {
            fieldMaxHealthOffset = resolved;
            break;
        }
    }
    for (const char *healthName : healthNames) {
        size_t resolved = Il2CppGetFieldOffset(kGameImage, "", "EnemyScript", healthName);
        if (resolved != static_cast<size_t>(-1)) {
            fieldEnemyHealthOffset = resolved;
            break;
        }
    }
    for (const char *maxHealthName : maxHealthNames) {
        size_t resolved = Il2CppGetFieldOffset(kGameImage, "", "EnemyScript", maxHealthName);
        if (resolved != static_cast<size_t>(-1)) {
            fieldEnemyMaxHealthOffset = resolved;
            break;
        }
    }

    addrInjectionStart = resolveAc("InjectionDetector", "StartDetectionInternal", 1);
    addrInjectionDetected = resolveAc("InjectionDetector", "OnInjectionDetected", 0);
    addrInjectionAssemblyLoaded = resolveAc("InjectionDetector", "OnNewAssemblyLoaded", 2);
    addrInjectionFind = resolveAc("InjectionDetector", "FindInjectionInCurrentAssemblies", 0);
    addrAssemblyAllowed = resolveAc("InjectionDetector", "AssemblyAllowed", 1);
    addrAssemblyHash = resolveAc("InjectionDetector", "GetAssemblyHash", 1);
    addrObscuredStart = resolveAc("ObscuredCheatingDetector", "StartDetectionInternal", 1);
    addrObscuredDetected = resolveAc("ObscuredCheatingDetector", "OnCheatingDetected", 0);
    addrSpeedStart = resolveAc("SpeedHackDetector", "StartDetectionInternal", 4);
    addrWallStart = resolveAc("WallHackDetector", "StartDetectionInternal", 2);
    addrWallInit = resolveAc("WallHackDetector", "InitDetector", 0);
    addrWallDetect = resolveAc("WallHackDetector", "Detect", 0);
    addrAcmSlow = resolveGame("ACMON", "SlowUpdate", 0);
    addrAcmMy = resolveGame("ACMON", "MyUpdate", 0);
    addrAcmStatic = resolveGame("ACMON", "StaticUpdate", 0);
    addrAcmPrepare = resolveGame("ACMON", "Prepare", 0);
    addrBanned = resolveGame("ObjectsHolderScript", "Banned", 1);
    addrSkin = resolveGame("SkinDescObj", "get_hasItem", 0);

    FBLOG("resolve addrs ps=%p pu=%p wu=%p move=%p dmg=%p die=%p skin=%p", addrPlayerStart,
          addrPlayerUpdate, addrWeaponUpdate, addrCCMove, addrApplyDamage, addrDie, addrSkin);
    gFunctionsResolved.store(true);
}

bool hookAt(void *target, void *replacement, void **original) {
    if (target == nullptr) {
        return false;
    }
    return DobbyHook(target, replacement, original) == 0;
}

void tryInstallHooks() {
    if (!gFunctionsResolved.load()) {
        return;
    }

    std::lock_guard<std::mutex> lock(gHookMutex);
    uint64_t pending = gPendingHooks.load();
    uint64_t installed = gInstalledHooks.load();
    uint64_t wanted = pending & ~installed;
    if (wanted == 0) {
        return;
    }

    for (const HookSpec &spec : gHookSpecs) {
        if ((wanted & spec.bit) == 0 || spec.target == nullptr || *spec.target == nullptr) {
            continue;
        }
        if (hookAt(*spec.target, spec.replacement, spec.original)) {
            installed |= spec.bit;
        } else {
            FBLOG("hook failed bit=%llu target=%p", static_cast<unsigned long long>(spec.bit), *spec.target);
        }
    }
    gInstalledHooks.store(installed);
}

void requestHooks(uint64_t hooks) {
    gPendingHooks.fetch_or(hooks);
    tryInstallHooks();
}

void *gameHookThread(void *) {
    FBLOG("gameHookThread start");
    sleep(5);
    Il2CppAttach();
    FBLOG("Il2CppAttach done");
    gIl2CppReady.store(true);
    for (int attempt = 0; attempt < 300; ++attempt) {
        if (!Il2CppIsAssembliesLoaded()) {
            if (attempt % 10 == 0) FBLOG("assemblies not ready %d", attempt);
            sleep(1);
            continue;
        }
        FBLOG("assemblies ready %d", attempt);
        resolveFunctions();
        requestHooks(kHookSkin);
        if (gDeviceSpoof.load()) {
            installDeviceSpoofHooks();
        }
        if (gFunctionsResolved.load()) {
            FBLOG("functions resolved");
            return nullptr;
        }
        sleep(1);
    }
    FBLOG("gameHookThread gave up");
    return nullptr;
}

bool isLocal(void *player) {
    return player != nullptr && isLocalPlayer != nullptr && miIsLocalPlayer != nullptr &&
           isLocalPlayer(player, miIsLocalPlayer);
}

int teamOf(void *player) {
    if (player == nullptr || fieldTeamOffset == static_cast<size_t>(-1)) {
        return -1;
    }
    return *reinterpret_cast<const int *>(static_cast<const char *>(player) + fieldTeamOffset);
}

bool isPawnDead(void *player) {
    if (player == nullptr || fieldPawnDeadOffset == static_cast<size_t>(-1)) {
        return false;
    }
    return *reinterpret_cast<const bool *>(static_cast<const char *>(player) + fieldPawnDeadOffset);
}

void registerPlayer(void *player) {
    if (player == nullptr) {
        return;
    }
    std::lock_guard<std::mutex> lock(gEntityMutex);
    if (std::find(gPlayerList.begin(), gPlayerList.end(), player) == gPlayerList.end()) {
        gPlayerList.push_back(player);
    }
}

bool isEnemyEntity(void *player) {
    if (player == nullptr) {
        return false;
    }
    std::lock_guard<std::mutex> lock(gEntityMutex);
    return std::find(gEnemyEntities.begin(), gEnemyEntities.end(), player) != gEnemyEntities.end();
}

void registerEnemyEntity(void *entity, void *playerScript) {
    if (entity == nullptr) {
        return;
    }
    {
        std::lock_guard<std::mutex> lock(gEntityMutex);
        if (std::find(gEnemyEntities.begin(), gEnemyEntities.end(), entity) == gEnemyEntities.end()) {
            gEnemyEntities.push_back(entity);
        }
    }
    registerPlayer(playerScript != nullptr ? playerScript : entity);
}

bool isEnemy(void *player) {
    if (player == nullptr || player == gLocalPlayer.load()) {
        return false;
    }
    if (isEnemyEntity(player)) {
        return true;
    }
    if (gPlayerScriptClass != nullptr &&
        *reinterpret_cast<void **>(player) == gPlayerScriptClass && isPawnDead(player)) {
        return false;
    }
    void *local = gLocalPlayer.load();
    if (local == nullptr || fieldTeamOffset == static_cast<size_t>(-1)) {
        return true;
    }
    int localTeam = teamOf(local);
    int targetTeam = teamOf(player);
    return localTeam < 0 || targetTeam < 0 || localTeam != targetTeam;
}

void refreshScenePlayers() {
    static std::chrono::steady_clock::time_point lastRefresh{};
    std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    if (now - lastRefresh < std::chrono::seconds(1)) {
        return;
    }
    lastRefresh = now;
    if (addrFindObjectsOfType == nullptr || miFindObjectsOfType == nullptr ||
        klassPlayerScript == nullptr || klassEnemyScript == nullptr) {
        return;
    }
    using FindObjectsFn = Il2CppArray<void *> *(*)(void *, const MethodInfo *);
    FindObjectsFn findObjects = reinterpret_cast<FindObjectsFn>(addrFindObjectsOfType);
    void *classes[2] = {klassPlayerScript, klassEnemyScript};
    int found[2] = {-1, -1};
    std::vector<void *> players;
    std::vector<void *> enemies;
    for (int index = 0; index < 2; ++index) {
        Il2CppObject *typeObject = Il2CppClassGetTypeObject(classes[index]);
        if (typeObject == nullptr) {
            continue;
        }
        Il2CppArray<void *> *array = findObjects(typeObject, miFindObjectsOfType);
        if (array == nullptr) {
            continue;
        }
        int count = array->getLength();
        found[index] = count;
        for (int i = 0; i < count; ++i) {
            void *object = array->m_Items[i];
            if (object == nullptr) {
                continue;
            }
            if (index == 0) {
                players.push_back(object);
            } else {
                enemies.push_back(object);
            }
        }
    }
    if (found[0] < 0 && found[1] < 0) {
        return;
    }
    void *local = gLocalPlayer.load();
    if (local == nullptr && getMainCamera != nullptr && miGetMainCamera != nullptr &&
        fieldCameraCompOffset != static_cast<size_t>(-1)) {
        void *mainCam = getMainCamera(miGetMainCamera);
        if (mainCam != nullptr) {
            for (void *object : players) {
                void *camComp = *reinterpret_cast<void **>(
                        static_cast<char *>(object) + fieldCameraCompOffset);
                if (camComp == mainCam) {
                    local = object;
                    FBLOG("local-detect: camera match local=%p cam=%p", object, mainCam);
                    break;
                }
            }
        }
    }
    {
        std::lock_guard<std::mutex> lock(gEntityMutex);
        gPlayerList = players;
        gEnemyEntities = enemies;
        for (void *object : enemies) {
            if (std::find(gPlayerList.begin(), gPlayerList.end(), object) == gPlayerList.end()) {
                gPlayerList.push_back(object);
            }
        }
    }
    gLocalPlayer.store(local);
    static std::atomic<int> refreshLogFrames{0};
    if (refreshLogFrames.fetch_add(1) % 5 == 0) {
        FBLOG("scene refresh ps=%d enemy=%d list=%zu local=%p", found[0], found[1], gPlayerList.size(), local);
    }
}

Vec3 entityPosition(void *entity) {
    if (entity == nullptr || getComponentTransform == nullptr || getTransformPosition == nullptr ||
        miGetComponentTransform == nullptr || miGetTransformPosition == nullptr) {
        return Vec3{0.0f, 0.0f, 0.0f};
    }
    void *transform = getComponentTransform(entity, miGetComponentTransform);
    return transform != nullptr ? getTransformPosition(transform, miGetTransformPosition) : Vec3{0.0f, 0.0f, 0.0f};
}

float aimBoneOffset() {
    switch (gAimBone.load()) {
        case 1: return 1.2f;
        case 2: return 0.5f;
        default: return 1.7f;
    }
}

float distanceSq(Vec3 a, Vec3 b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

float angleDegrees(Vec3 forward, Vec3 target) {
    float fl = sqrtf(forward.x * forward.x + forward.y * forward.y + forward.z * forward.z);
    float tl = sqrtf(target.x * target.x + target.y * target.y + target.z * target.z);
    if (fl <= 0.001f || tl <= 0.001f) {
        return 180.0f;
    }
    float dot = (forward.x * target.x + forward.y * target.y + forward.z * target.z) / (fl * tl);
    if (dot > 1.0f) dot = 1.0f;
    if (dot < -1.0f) dot = -1.0f;
    return acosf(dot) * 57.2957795f;
}

bool hasLineOfSight(Vec3 from, Vec3 to) {
    if (!gSilentAimLos.load() || linecast == nullptr || miLinecast == nullptr) {
        return true;
    }
    Vec3 delta{to.x - from.x, to.y - from.y, to.z - from.z};
    float length = sqrtf(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
    if (length <= 0.5f) {
        return true;
    }
    float step = 0.4f / length;
    Vec3 start{from.x + delta.x * step, from.y + delta.y * step, from.z + delta.z * step};
    Vec3 end{to.x - delta.x * step, to.y - delta.y * step, to.z - delta.z * step};
    return !linecast(start, end, ~(1 << 2), miLinecast);
}

const uint8_t kFont[41][5] = {
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, {0x00, 0x42, 0x7F, 0x40, 0x00},
    {0x42, 0x61, 0x51, 0x49, 0x46}, {0x21, 0x41, 0x45, 0x4B, 0x31},
    {0x18, 0x14, 0x12, 0x7F, 0x10}, {0x27, 0x45, 0x45, 0x45, 0x39},
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, {0x01, 0x71, 0x09, 0x05, 0x03},
    {0x36, 0x49, 0x49, 0x49, 0x36}, {0x06, 0x49, 0x49, 0x29, 0x1E},
    {0x7E, 0x11, 0x11, 0x11, 0x7E}, {0x7F, 0x49, 0x49, 0x49, 0x36},
    {0x3E, 0x41, 0x41, 0x41, 0x22}, {0x7F, 0x41, 0x41, 0x22, 0x1C},
    {0x7F, 0x49, 0x49, 0x49, 0x41}, {0x7F, 0x09, 0x09, 0x09, 0x01},
    {0x3E, 0x41, 0x49, 0x49, 0x7A}, {0x7F, 0x08, 0x08, 0x08, 0x7F},
    {0x00, 0x41, 0x7F, 0x41, 0x00}, {0x20, 0x40, 0x41, 0x3F, 0x01},
    {0x7F, 0x08, 0x14, 0x22, 0x41}, {0x7F, 0x40, 0x40, 0x40, 0x40},
    {0x7F, 0x02, 0x0C, 0x02, 0x7F}, {0x7F, 0x04, 0x08, 0x10, 0x7F},
    {0x3E, 0x41, 0x41, 0x41, 0x3E}, {0x7F, 0x09, 0x09, 0x09, 0x06},
    {0x3E, 0x41, 0x51, 0x21, 0x5E}, {0x7F, 0x09, 0x19, 0x29, 0x46},
    {0x46, 0x49, 0x49, 0x49, 0x31}, {0x01, 0x01, 0x7F, 0x01, 0x01},
    {0x7F, 0x40, 0x40, 0x40, 0x7F}, {0x1F, 0x20, 0x40, 0x20, 0x1F},
    {0x7F, 0x20, 0x18, 0x20, 0x7F}, {0x63, 0x14, 0x08, 0x14, 0x63},
    {0x07, 0x08, 0x70, 0x08, 0x07}, {0x61, 0x51, 0x49, 0x45, 0x43},
    {0x00, 0x00, 0x00, 0x00, 0x00}, {0x00, 0x36, 0x36, 0x00, 0x00},
    {0x00, 0x60, 0x60, 0x00, 0x00}, {0x08, 0x08, 0x08, 0x08, 0x08},
    {0x20, 0x10, 0x08, 0x04, 0x02},
};

int glyphIndex(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'Z') return 10 + c - 'A';
    if (c >= 'a' && c <= 'z') return 10 + c - 'a';
    switch (c) {
        case ':': return 37;
        case '.': return 38;
        case '-': return 39;
        case '/': return 40;
        default: return 36;
    }
}

FeatureColor rainbowColor(float phase) {
    float r = (sinf(phase) + 1.0f) * 0.5f;
    float g = (sinf(phase + 2.094395f) + 1.0f) * 0.5f;
    float b = (sinf(phase + 4.188790f) + 1.0f) * 0.5f;
    return FeatureColor{r, g, b, 1.0f};
}

void drawText(float x, float y, float scale, FeatureColor color, const char *text) {
    if (text == nullptr || glColor == nullptr || glBegin == nullptr || glVertex3 == nullptr ||
        glEnd == nullptr || miGlColor == nullptr || miGlBegin == nullptr ||
        miGlVertex3 == nullptr || miGlEnd == nullptr) {
        return;
    }
    glColor(color, miGlColor);
    glBegin(1, miGlBegin);
    for (const char *p = text; *p != '\0'; ++p) {
        const uint8_t *glyph = kFont[glyphIndex(*p)];
        for (int column = 0; column < 5; ++column) {
            uint8_t bits = glyph[column];
            for (int row = 0; row < 7; ++row) {
                if ((bits & (1u << row)) == 0) {
                    continue;
                }
                float px = x + static_cast<float>(column) * scale;
                float py = y + static_cast<float>(row) * scale;
                glVertex3(px, py, 0.0f, miGlVertex3);
                glVertex3(px + scale * 0.8f, py, 0.0f, miGlVertex3);
            }
        }
        x += scale * 6.0f;
    }
    glEnd(miGlEnd);
}

void lineOriginPoint(int origin, int width, int height, float &x, float &y) {
    switch (origin) {
        case 1: x = static_cast<float>(width) * 0.5f; y = static_cast<float>(height) * 0.5f; break;
        case 2: x = static_cast<float>(width) * 0.5f; y = static_cast<float>(height); break;
        case 3: x = 0.0f; y = static_cast<float>(height) * 0.5f; break;
        case 4: x = static_cast<float>(width); y = static_cast<float>(height) * 0.5f; break;
        default: x = static_cast<float>(width) * 0.5f; y = 0.0f; break;
    }
}

const char *nameOfPlayer(void *player) {
    if (isEnemyEntity(player)) {
        return "BOT";
    }
    if (player == nullptr || addrGetPlayerName == nullptr || miGetPlayerName == nullptr) {
        return "ENEMY";
    }
    using GetNameFn = Il2CppString *(*)(void *, const MethodInfo *);
    GetNameFn getName = reinterpret_cast<GetNameFn>(addrGetPlayerName);
    Il2CppString *name = getName(player, miGetPlayerName);
    const char *text = name != nullptr ? name->CString() : nullptr;
    return text != nullptr && text[0] != '\0' ? text : "ENEMY";
}

int valueAtOffset(void *player, size_t offset, int fallback) {
    if (player == nullptr || offset == static_cast<size_t>(-1)) {
        return fallback;
    }
    return *reinterpret_cast<int *>(static_cast<char *>(player) + offset);
}

int healthOf(void *player) {
    if (isEnemyEntity(player)) {
        int value = fieldEnemyHealthOffset != static_cast<size_t>(-1)
                ? valueAtOffset(player, fieldEnemyHealthOffset + 8, -1)
                : -1;
        if (value < 0) {
            value = valueAtOffset(player, fieldEnemyHealthOffset, 100);
        }
        return value;
    }
    int value = fieldHealthOffset != static_cast<size_t>(-1)
            ? valueAtOffset(player, fieldHealthOffset + 8, -1)
            : -1;
    if (value < 0) {
        value = valueAtOffset(player, fieldHealthOffset, 100);
    }
    return value;
}

int maxHealthOf(void *player) {
    if (isEnemyEntity(player)) {
        int value = fieldEnemyMaxHealthOffset != static_cast<size_t>(-1)
                ? valueAtOffset(player, fieldEnemyMaxHealthOffset + 8, -1)
                : -1;
        if (value <= 0) {
            value = valueAtOffset(player, fieldEnemyMaxHealthOffset, 100);
        }
        return value > 0 ? value : 100;
    }
    if (getPlayerMaxHealth != nullptr && miGetMaxHealth != nullptr) {
        int value = getPlayerMaxHealth(player, miGetMaxHealth);
        if (value > 0) {
            return value;
        }
    }
    int value = valueAtOffset(player, fieldMaxHealthOffset, 100);
    return value > 0 ? value : 100;
}

const char *weaponNameOf(void *player) {
    if (isEnemyEntity(player)) {
        return "BOT";
    }
    if (player == nullptr) {
        return "WPN";
    }
    void *weapon = *reinterpret_cast<void **>(static_cast<char *>(player) + 0x130);
    if (weapon == nullptr) {
        return "WPN";
    }
    int id = *reinterpret_cast<int *>(static_cast<char *>(weapon) + 0x220);
    switch (id) {
        case 0: return "Colt";
        case 1: return "AK-47";
        case 2: return "Revolver";
        case 3: return "Kriss";
        case 4: return "D-Eagle";
        case 5: return "Glock";
        case 6: return "RPK";
        case 7: return "L96A1";
        case 8: return "M4A1";
        case 9: return "MP-5K";
        case 10: return "USP45";
        case 11: return "Barrett";
        case 12: return "SVD";
        case 13: return "M249";
        case 14: return "Mosin";
        case 15: return "MP-155";
        case 16: return "Nova";
        case 17: return "SR-3";
        case 18: return "Pa";
        case 19: return "Machado";
        case 20: return "Mac 10";
        case 21: return "P90";
        case 22: return "Pecheneg";
        case 23: return "Shotgun";
        case 24: return "Scar";
        case 25: return "Striker";
        case 28: return "Negev";
        case 29: return "SIG";
        case 30: return "PPSH";
        case 31: return "Secret RPK";
        case 32: return "UMP";
        case 33: return "Tec-9";
        case 34: return "Knife";
        case 35: return "AK-74";
        case 36: return "Hawk";
        case 37: return "Famas";
        case 38: return "Spas";
        case 39: return "Five-Seven";
        case 40: return "Asval";
        case 41: return "Bizon";
        case 42: return "SCAR-20";
        case 43: return "Candy Cane";
        case 44: return "VSS";
        case 45: return "Saiga";
        case 46: return "G36C";
        case 47: return "DP-12";
        case 48: return "Karambit";
        case 49: return "Borboleta";
        case 50: return "Kama";
        case 51: return "Kukri";
        case 52: return "Ranger";
        case 53: return "Sparta";
        case 54: return "Tactic";
        case 55: return "Tanto";
        case 56: return "Talisma";
        case 57: return "Vasp";
        case 58: return "Groza";
        case 59: return "Scorpion";
        case 60: return "Broken Bottle";
        case 61: return "AK Borisenko";
        case 62: return "L96A1 Skull";
        default: return "WPN";
    }
}

void setMaterialInt(void *material, const char *name, int value) {
    if (materialSetInt == nullptr || material == nullptr) {
        return;
    }
    materialSetInt(material, Il2CppString::Create(name), value, miMaterialSetInt);
}

static int effectiveChamsStyle() {
    int style = gChamsStyle.load();
    if (style == 0) return gChamsWalls.load() ? 2 : 1;
    return std::max(1, std::min(5, style));
}

static bool chamsWithinDistance(void *target) {
    int limit = gChamsDistance.load();
    if (limit >= 500 || gLocalPlayer == nullptr || target == nullptr) return true;
    Vec3 a = entityPosition(gLocalPlayer.load());
    Vec3 b = entityPosition(target);
    float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz <= static_cast<float>(limit * limit);
}

void *createHologramMaterial(FeatureColor color, int style, int glow) {
    if (shaderFind == nullptr || materialCtor == nullptr) {
        static std::atomic<int> missLog{0};
        if (missLog.fetch_add(1) == 0) {
            FBLOG("chams: no shaderFind/materialCtor sf=%p mc=%p", shaderFind, materialCtor);
        }
        return nullptr;
    }
    void *shader = shaderFind(Il2CppString::Create("Hidden/Internal-Colored"), miShaderFind);
    if (shader == nullptr) {
        static std::atomic<int> shLog{0};
        if (shLog.fetch_add(1) < 3) {
            FBLOG("chams: Shader.Find('Hidden/Internal-Colored') = null (mi=%p)", miShaderFind);
        }
        return nullptr;
    }
    void *material = Il2CppCreateClassInstance(kCoreImage, "UnityEngine", "Material");
    if (material == nullptr) {
        static std::atomic<int> matLog{0};
        if (matLog.fetch_add(1) < 3) {
            FBLOG("chams: Material ctor instance null (shader=%p)", shader);
        }
        return nullptr;
    }
    materialCtor(material, shader, miMaterialCtor);
    static std::atomic<int> okLog{0};
    if (okLog.fetch_add(1) < 3) {
        FBLOG("chams: material ready mat=%p shader=%p color=(%.2f,%.2f,%.2f,%.2f)",
              material, shader, color.r, color.g, color.b, color.a);
    }
    if (materialSetColor != nullptr) {
        materialSetColor(material, Il2CppString::Create("_Color"), color, miMaterialSetColor);
    }
    int zTest = (style == 2 || style == 3 || style == 4) ? 8 : 4;
    int dstBlend = (style == 4 || glow > 0) ? 1 : 10;
    setMaterialInt(material, "_SrcBlend", 5);
    setMaterialInt(material, "_DstBlend", dstBlend);
    setMaterialInt(material, "_ZWrite", 0);
    setMaterialInt(material, "_Cull", 0);
    setMaterialInt(material, "_ZTest", zTest);
    return material;
}

void setRendererHologram(void *renderer, void *material) {
    if (renderer == nullptr || material == nullptr) {
        return;
    }
    {
        std::lock_guard<std::mutex> lock(gRestoreMutex);
        if (gOriginalRendererMaterials.find(renderer) == gOriginalRendererMaterials.end()) {
            void *original = rendererGetMaterial != nullptr && miRendererGetMaterial != nullptr
                    ? rendererGetMaterial(renderer, miRendererGetMaterial) : nullptr;
            gOriginalRendererMaterials[renderer] = original;
        }
    }
    if (rendererSetMaterial != nullptr) {
        rendererSetMaterial(renderer, material, miRendererSetMaterial);
    }
    if (rendererSetSharedMaterial != nullptr) {
        rendererSetSharedMaterial(renderer, material, miRendererSetSharedMaterial);
    }
}

void restoreAllRendererMaterials() {
    std::lock_guard<std::mutex> lock(gRestoreMutex);
    for (const auto &entry : gOriginalRendererMaterials) {
        if (entry.second == nullptr) {
            continue;
        }
        if (rendererSetMaterial != nullptr) {
            rendererSetMaterial(entry.first, entry.second, miRendererSetMaterial);
        }
        if (rendererSetSharedMaterial != nullptr) {
            rendererSetSharedMaterial(entry.first, entry.second, miRendererSetSharedMaterial);
        }
    }
    gOriginalRendererMaterials.clear();
    gHologramMaterial = nullptr;
}

void applyHologramToPlayer(void *player, void *material) {
    if (player == nullptr || material == nullptr) {
        return;
    }
    if (gPlayerScriptClass == nullptr || *reinterpret_cast<void **>(player) != gPlayerScriptClass) {
        return;
    }
    void *skin = nullptr;
    void *head = nullptr;
    if (fieldSkinOffset != static_cast<size_t>(-1)) {
        skin = *reinterpret_cast<void **>(reinterpret_cast<char *>(player) + fieldSkinOffset);
    }
    if (fieldHeadOffset != static_cast<size_t>(-1)) {
        head = *reinterpret_cast<void **>(reinterpret_cast<char *>(player) + fieldHeadOffset);
    }
    static std::atomic<int> chamsApplyLog(0);
    if (chamsApplyLog.fetch_add(1) < 5) {
        FBLOG("chams apply player=%p skin=%p head=%p", player, skin, head);
    }
    setRendererHologram(skin, material);
    setRendererHologram(head, material);
}

void applyMaterialChams() {
    if (!gChams.load()) {
        return;
    }
    if (shaderFind == nullptr || materialCtor == nullptr) {
        return;
    }
    if (fieldSkinOffset == static_cast<size_t>(-1) && fieldHeadOffset == static_cast<size_t>(-1)) {
        return;
    }
    int style = effectiveChamsStyle();
    int glow = std::max(0, std::min(100, gChamsGlow.load()));
    float boost = 1.0f + static_cast<float>(glow) / 100.0f;

    auto makeChamsMat = [&](float r, float g, float b, float a, int matStyle,
                            void *&mat, FeatureColor &cached, int &cachedStyle, int &cachedGlow) {
        r = std::min(1.0f, r * boost);
        g = std::min(1.0f, g * boost);
        b = std::min(1.0f, b * boost);
        FeatureColor color{r, g, b, a};
        if (mat == nullptr || matStyle != cachedStyle || glow != cachedGlow ||
            color.r != cached.r || color.g != cached.g || color.b != cached.b || color.a != cached.a) {
            void *created = createHologramMaterial(color, matStyle, glow);
            if (created != nullptr) { mat = created; cached = color; cachedStyle = matStyle; cachedGlow = glow; }
        }
        return mat;
    };

    float alpha = static_cast<float>(gChamsAlpha.load()) / 100.0f;
    float cr = gChamsColorR.load(), cg = gChamsColorG.load(), cb = gChamsColorB.load();
    if (gChamsRainbow.load()) {
        int period = std::max(1, 20000 / std::max(1, gGlRainbowSpeed.load()));
        float t = static_cast<float>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count() % period) / static_cast<float>(period);
        float h = t * 6.0f; int i = (int)h; float f = h - i;
        float q = 1.0f - f;
        switch (i % 6) { case 0: cr=1;cg=f;cb=0; break; case 1: cr=q;cg=1;cb=0; break; case 2: cr=0;cg=1;cb=f; break; case 3: cr=0;cg=q;cb=1; break; case 4: cr=f;cg=0;cb=1; break; default: cr=1;cg=0;cb=q; break; }
    }
    if (style == 5) alpha *= 0.4f;

    bool visibleOnly = (style == 1 || style == 5);
    if (visibleOnly && !gChamsShowVisible.load()) return;
    if (!visibleOnly && !gChamsShowWall.load()) return;
    float mr = (style == 3) ? gChamsWallR.load() : cr;
    float mg = (style == 3) ? gChamsWallG.load() : cg;
    float mb = (style == 3) ? gChamsWallB.load() : cb;
    void *material = makeChamsMat(mr, mg, mb, alpha, style,
                                  gHologramMaterial, gHologramColor, gHologramStyle, gHologramGlow);

    int applied = 0;
    for (void *player : gPlayerList) {
        if (player == nullptr || player == gLocalPlayer.load()) continue;
        if (isPawnDead(player)) continue;
        if (!gChamsTeammates.load() && !isEnemy(player)) continue;
        if (!chamsWithinDistance(player)) continue;
        applyHologramToPlayer(player, material);
        ++applied;
    }
    for (void *entity : gEnemyEntities) {
        if (!chamsWithinDistance(entity)) continue;
        applyHologramToPlayer(entity, material);
        ++applied;
    }
    static std::atomic<int> applyLog{0};
    int c = applyLog.fetch_add(1);
    if (c < 3 || (c % 600) == 0) {
        FBLOG("chams applied=%d list=%zu enemies=%zu style=%d", applied, gPlayerList.size(), gEnemyEntities.size(), style);
    }
}

void *findClosestEnemy(void *from) {
    void *target = nullptr;
    Vec3 fromPos = entityPosition(from);
    float best = 0.0f;
    for (void *player : snapshotPlayers()) {
        if (!isEnemy(player)) {
            continue;
        }
        Vec3 pos = entityPosition(player);
        float squared = distanceSq(pos, fromPos);
        if (target == nullptr || squared < best) {
            target = player;
            best = squared;
        }
    }
    return target;
}

void applyUnderground(void *local) {
    if (local == nullptr || local != gLocalPlayer.load() ||
        getComponentTransform == nullptr || getTransformPosition == nullptr ||
        setTransformPosition == nullptr || miGetComponentTransform == nullptr ||
        miGetTransformPosition == nullptr || miSetTransformPosition == nullptr) {
        return;
    }
    void *transform = getComponentTransform(local, miGetComponentTransform);
    if (transform == nullptr) {
        return;
    }
    Vec3 position = getTransformPosition(transform, miGetTransformPosition);
    void *controller = gLocalCharacterController.load();
    if (gUnderground.load()) {
        if (!gWasUnderground.load()) {
            gSavedGroundY.store(position.y);
            gWasUnderground.store(true);
        }
        if (controller != nullptr && setDetectCollisions != nullptr && miSetDetectCollisions != nullptr) {
            setDetectCollisions(controller, false, miSetDetectCollisions);
        }
        position.y = gSavedGroundY.load() - gUndergroundDepth.load();
        setTransformPosition(transform, position, miSetTransformPosition);
    } else if (gWasUnderground.load()) {
        if (controller != nullptr && setDetectCollisions != nullptr && miSetDetectCollisions != nullptr) {
            setDetectCollisions(controller, true, miSetDetectCollisions);
        }
        position.y = gSavedGroundY.load();
        setTransformPosition(transform, position, miSetTransformPosition);
        gWasUnderground.store(false);
    }
}

void setObscuredInt(void *field, int value) {
    if (field == nullptr) {
        return;
    }
    struct ObscuredIntLayout {
        int32_t currentValue;
        int32_t hiddenValue;
        int32_t key;
    };
    ObscuredIntLayout *obscured = reinterpret_cast<ObscuredIntLayout *>(field);
    int32_t key = obscured->key != 0 ? obscured->key : 0x5A5A5A5A;
    obscured->key = key;
    obscured->currentValue = value;
    obscured->hiddenValue = value ^ key;
}

int currentWeaponIndex(void *player) {
    if (player == nullptr) {
        return 0;
    }
    static size_t offset = []() -> size_t {
        const char *names[] = {"weaponIndex", "_weaponIndex", "numWeapon", "currentWeapon", "weapon", "_weapon"};
        for (const char *name : names) {
            size_t resolved = Il2CppGetFieldOffset(kGameImage, "", "PlayerScript", name);
            if (resolved != static_cast<size_t>(-1)) {
                return resolved;
            }
        }
        return static_cast<size_t>(-1);
    }();
    if (offset == static_cast<size_t>(-1)) {
        return 0;
    }
    return *reinterpret_cast<const int *>(static_cast<const char *>(player) + offset);
}

void shootAt(void *player, void *target) {
    if (player == nullptr || target == nullptr || oldCreateShotHook == nullptr) {
        return;
    }
    Vec3 origin = entityPosition(player);
    Vec3 targetPos = entityPosition(target);
    origin.y += 1.6f;
    targetPos.y += aimBoneOffset();
    Vec3 direction{targetPos.x - origin.x, targetPos.y - origin.y, targetPos.z - origin.z};
    float length = sqrtf(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
    if (length <= 0.001f) {
        return;
    }
    direction.x /= length;
    direction.y /= length;
    direction.z /= length;
    int weapon = currentWeaponIndex(player);
    oldCreateShotHook(player, origin, direction, weapon, miCreateShot);
}

float cameraGetFieldOfView(void *camera, const MethodInfo *method) {
    int custom = gFovChanger.load();
    if (custom > 0 && getMainCamera != nullptr && miGetMainCamera != nullptr &&
        camera == getMainCamera(miGetMainCamera)) {
        return static_cast<float>(custom);
    }
    return oldCameraGetFieldOfView != nullptr ? oldCameraGetFieldOfView(camera, method) : 60.0f;
}

void createShotHook(void *player, Vec3 origin, Vec3 direction, int numWeapon, const MethodInfo *method) {
    if (oldCreateShotHook == nullptr) {
        return;
    }
    bool aimActive = gAimbot.load() || gSilentAim360.load() || gSilentAimScreen.load();
    if ((player == gLocalPlayer.load() || isLocal(player)) && aimActive &&
        getMainCamera != nullptr && miGetMainCamera != nullptr) {
        void *camera = getMainCamera(miGetMainCamera);
        if (camera != nullptr) {
            Vec3 cameraPosition = entityPosition(camera);
            void *target = nullptr;
            Vec3 bestDirection = direction;
            float bestScore = 0.0f;
            float maxDistance = gAimDistance.load();
            int width = getScreenWidth != nullptr && miGetScreenWidth != nullptr ? getScreenWidth(miGetScreenWidth) : 0;
            int height = getScreenHeight != nullptr && miGetScreenHeight != nullptr ? getScreenHeight(miGetScreenHeight) : 0;
            float screenRadius = gScreenRadius.load();
            float fovLimit = gSilentAim360.load() ? 180.0f : gAimFov.load() * 0.5f;
            bool screenLimited = gSilentAimScreen.load();
            for (void *candidate : snapshotPlayers()) {
                if (!isEnemy(candidate)) {
                    continue;
                }
                Vec3 position = entityPosition(candidate);
                position.y += aimBoneOffset();
                Vec3 toOrigin{position.x - origin.x, position.y - origin.y, position.z - origin.z};
                float distSq = toOrigin.x * toOrigin.x + toOrigin.y * toOrigin.y + toOrigin.z * toOrigin.z;
                if (distSq > maxDistance * maxDistance) {
                    continue;
                }
                Vec3 toCamera{position.x - cameraPosition.x, position.y - cameraPosition.y, position.z - cameraPosition.z};
                float angle = angleDegrees(direction, toCamera);
                if (angle > fovLimit) {
                    continue;
                }
                if (screenLimited) {
                    if (worldToScreenPoint == nullptr || miWorldToScreenPoint == nullptr ||
                        width <= 0 || height <= 0) {
                        continue;
                    }
                    Vec3 screen = worldToScreenPoint(camera, position, miWorldToScreenPoint);
                    float cx = static_cast<float>(width) * 0.5f;
                    float cy = static_cast<float>(height) * 0.5f;
                    float dx = screen.x - cx;
                    float dy = screen.y - cy;
                    if (screen.z <= 0.0f || dx * dx + dy * dy > screenRadius * screenRadius) {
                        continue;
                    }
                }
                if (!hasLineOfSight(origin, position)) {
                    continue;
                }
                float score = angle + distSq * 0.0001f;
                if (target == nullptr || score < bestScore) {
                    target = candidate;
                    bestScore = score;
                    float length = sqrtf(distSq);
                    if (length > 0.001f) {
                        bestDirection = Vec3{toOrigin.x / length, toOrigin.y / length, toOrigin.z / length};
                    }
                }
            }
            if (target != nullptr) {
                float smoothing = static_cast<float>(std::max(1, gAimSmoothing.load()));
                float blend = smoothing > 1.0f ? std::min(1.0f, 1.0f / (smoothing * 0.1f)) : 1.0f;
                direction.x += (bestDirection.x - direction.x) * blend;
                direction.y += (bestDirection.y - direction.y) * blend;
                direction.z += (bestDirection.z - direction.z) * blend;
                float length = sqrtf(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
                if (length > 0.001f) {
                    direction.x /= length;
                    direction.y /= length;
                    direction.z /= length;
                }
                static std::atomic<int> saLog{0};
                int sc = saLog.fetch_add(1);
                if (sc < 5 || (sc % 200) == 0) {
                    FBLOG("silent-aim -> target=%p (count=%d)", target, sc);
                }
            }
        }
    }
    oldCreateShotHook(player, origin, direction, numWeapon, method);
}

void applyDamage(void *instance, int amount, const MethodInfo *method) {
    if (gNoDeath.load() && isLocal(instance)) {
        return;
    }
    if (oldApplyDamage != nullptr) {
        oldApplyDamage(instance, amount, method);
    }
}

void die(void *instance, int idKiller, int myPoints, bool isHeadshot, short weaponType, short damage, const MethodInfo *method) {
    if (gNoDeath.load() && isLocal(instance)) {
        return;
    }
    if (oldDie != nullptr) {
        oldDie(instance, idKiller, myPoints, isHeadshot, weaponType, damage, method);
    }
}

float getNewSpeed(void *instance, float speed, const MethodInfo *method) {
    float result = oldGetNewSpeed != nullptr ? oldGetNewSpeed(instance, speed, method) : speed;
    if (isLocal(instance)) {
        float multiplier = gSpeedMultiplier.load();
        if (multiplier > 0.0f) {
            result *= multiplier;
        }
    }
    return result;
}

float getDamageMul(void *instance, const MethodInfo *method) {
    float result = oldGetDamageMul != nullptr ? oldGetDamageMul(instance, method) : 1.0f;
    if (isLocal(instance)) {
        float multiplier = gDamageMultiplier.load();
        if (multiplier > 0.0f) {
            result *= multiplier;
        }
    }
    return result;
}

void playerStart(void *instance, const MethodInfo *method) {
    if (oldPlayerStart != nullptr) {
        oldPlayerStart(instance, method);
    }
    registerPlayer(instance);
}

void localUpdate(void *instance, const MethodInfo *method) {
    if (oldLocalUpdate != nullptr) {
        oldLocalUpdate(instance, method);
    }
    if (instance == nullptr) {
        return;
    }
    void *previous = gLocalPlayer.load();
    if (previous != nullptr && previous != instance) {
        FBLOG("local-update: local changed %p -> %p (clear list)", previous, instance);
        {
            std::lock_guard<std::mutex> lock(gEntityMutex);
            gPlayerList.clear();
            gEnemyEntities.clear();
        }
        resetUndergroundState();
    }
    gLocalPlayer.store(instance);
    gLocalCharacterController.store(fieldPlayerControllerOffset != static_cast<size_t>(-1)
            ? *reinterpret_cast<void **>(static_cast<char *>(instance) + fieldPlayerControllerOffset)
            : nullptr);
    registerPlayer(instance);
    applyMaterialChams();
    bool localMods = gNoFallDamage.load() || gNoSpread.load() ||
                     (gAutoRespawn.load() && fieldNextRespawnOffset != static_cast<size_t>(-1));
    char *localBytes = static_cast<char *>(instance);
    if (!localMods) {
        std::lock_guard<std::mutex> lock(gBackupMutex);
        auto it = gLocalBackups.find(instance);
        if (it != gLocalBackups.end()) {
            *reinterpret_cast<float *>(localBytes + 0xB8) = it->second.fallA;
            *reinterpret_cast<float *>(localBytes + 0xBC) = it->second.fallB;
            *reinterpret_cast<float *>(localBytes + 0x4D8) = it->second.spread;
            if (fieldNextRespawnOffset != static_cast<size_t>(-1)) {
                *reinterpret_cast<float *>(localBytes + fieldNextRespawnOffset) = it->second.respawn;
            }
            gLocalBackups.erase(it);
        }
    } else {
        std::lock_guard<std::mutex> lock(gBackupMutex);
        if (gLocalBackups.find(instance) == gLocalBackups.end()) {
            LocalBackup b{};
            b.fallA = *reinterpret_cast<float *>(localBytes + 0xB8);
            b.fallB = *reinterpret_cast<float *>(localBytes + 0xBC);
            b.spread = *reinterpret_cast<float *>(localBytes + 0x4D8);
            b.respawn = fieldNextRespawnOffset != static_cast<size_t>(-1)
                    ? *reinterpret_cast<float *>(localBytes + fieldNextRespawnOffset) : 0.0f;
            gLocalBackups[instance] = b;
        }
        if (gNoFallDamage.load()) {
            *reinterpret_cast<float *>(localBytes + 0xB8) = 0.0f;
            *reinterpret_cast<float *>(localBytes + 0xBC) = 0.0f;
        }
        if (gNoSpread.load()) {
            *reinterpret_cast<float *>(localBytes + 0x4D8) = 0.0f;
        }
        if (gAutoRespawn.load() && isPawnDead(instance) && fieldNextRespawnOffset != static_cast<size_t>(-1)) {
            *reinterpret_cast<float *>(localBytes + fieldNextRespawnOffset) = 0.0f;
        }
    }
    if (gAutoFireAim.load()) {
        void *target = findClosestEnemy(instance);
        if (target != nullptr) {
            Vec3 local = entityPosition(instance);
            Vec3 enemy = entityPosition(target);
            if (distanceSq(local, enemy) <= gAimDistance.load() * gAimDistance.load()) {
                auto now = std::chrono::steady_clock::now();
                float elapsed = std::chrono::duration_cast<std::chrono::duration<float>>(now - gLastAutoFire).count();
                if (elapsed >= gAutoFireDelay.load()) {
                    shootAt(instance, target);
                    gLastAutoFire = now;
                }
            }
        }
    }
}

void playerUpdate(void *instance, const MethodInfo *method) {
    if (oldPlayerUpdate != nullptr) {
        oldPlayerUpdate(instance, method);
    }
    if (instance == nullptr) {
        return;
    }
    registerPlayer(instance);
    refreshScenePlayers();
    applyUnderground(instance);
}

void playerLateUpdate(void *instance, const MethodInfo *method) {
    if (oldPlayerLateUpdate != nullptr) {
        oldPlayerLateUpdate(instance, method);
    }
    if (instance != nullptr) {
        registerPlayer(instance);
    }
}

void playerSerialize(void *instance, void *stream, PhotonMessageInfoLayout info, const MethodInfo *method) {
    if (oldPlayerSerialize != nullptr) {
        oldPlayerSerialize(instance, stream, info, method);
    }
    if (instance != nullptr) {
        registerPlayer(instance);
    }
}

void enemyLateUpdate(void *instance, const MethodInfo *method) {
    if (oldEnemyLateUpdate != nullptr) {
        oldEnemyLateUpdate(instance, method);
    }
    registerEnemyEntity(instance, nullptr);
}

void botUpdate(void *instance, const MethodInfo *method) {
    if (oldBotUpdate != nullptr) {
        oldBotUpdate(instance, method);
    }
    if (instance == nullptr) {
        return;
    }
    static size_t botPsOffset = []() -> size_t {
        const char *names[] = {"playerScript", "_playerScript", "player", "ps"};
        for (const char *name : names) {
            size_t resolved = Il2CppGetFieldOffset(kGameImage, "", "BotScript", name);
            if (resolved != static_cast<size_t>(-1)) {
                return resolved;
            }
        }
        return static_cast<size_t>(-1);
    }();
    if (botPsOffset != static_cast<size_t>(-1)) {
        void *ps = *reinterpret_cast<void **>(static_cast<char *>(instance) + botPsOffset);
        if (ps != nullptr) {
            registerPlayer(ps);
        }
    }
}

void fireOnPostRender(void *camera, const MethodInfo *method) {
    if (oldFireOnPostRender != nullptr) {
        oldFireOnPostRender(camera, method);
    }
    static std::atomic<int> fireLogFrames{0};
    if (fireLogFrames.fetch_add(1) % 300 == 0) {
        FBLOG("fireOnPostRender hit esp=%d cam=%p w2s=%p/%p glPush=%p glLoad=%p glColor=%p glBegin=%p glVertex=%p glEnd=%p players=%zu local=%p",
              gEsp.load() ? 1 : 0, camera, reinterpret_cast<void *>(worldToScreenPoint),
              reinterpret_cast<void *>(const_cast<MethodInfo *>(miWorldToScreenPoint)),
              reinterpret_cast<void *>(glPushMatrix), reinterpret_cast<void *>(glLoadPixelMatrix),
              reinterpret_cast<void *>(glColor), reinterpret_cast<void *>(glBegin),
              reinterpret_cast<void *>(glVertex3), reinterpret_cast<void *>(glEnd),
              gPlayerList.size(), gLocalPlayer.load());
    }
    bool overlay = gCrosshair.load() || gFpsCounter.load() || gWatermark.load() || gAimFovCircle.load() ||
            gFovChanger.load() > 0;
    if ((!gEsp.load() && !overlay) || camera == nullptr ||
        worldToScreenPoint == nullptr || glPushMatrix == nullptr || glPopMatrix == nullptr ||
        glLoadPixelMatrix == nullptr || glColor == nullptr || glBegin == nullptr ||
        glVertex3 == nullptr || glEnd == nullptr || miWorldToScreenPoint == nullptr ||
        miGlPushMatrix == nullptr || miGlPopMatrix == nullptr || miGlLoadPixelMatrix == nullptr ||
        miGlColor == nullptr || miGlBegin == nullptr || miGlVertex3 == nullptr || miGlEnd == nullptr) {
        return;
    }
    int width = getScreenWidth != nullptr && miGetScreenWidth != nullptr ? getScreenWidth(miGetScreenWidth) : 0;
    int height = getScreenHeight != nullptr && miGetScreenHeight != nullptr ? getScreenHeight(miGetScreenHeight) : 0;
    if (width <= 0 || height <= 0) {
        return;
    }

    struct EspEntry {
        void *player;
        Vec3 world;
        Vec3 feet;
        Vec3 head;
        float distance;
        bool visible;
    };
    std::vector<EspEntry> entries;
    bool hasLocalPosition = gLocalPlayer.load() != nullptr;
    Vec3 localPosition = hasLocalPosition ? entityPosition(gLocalPlayer.load()) : Vec3{0.0f, 0.0f, 0.0f};
    float maxDistanceSq = gEspDistance.load() * gEspDistance.load();
    bool showTeammates = gEspTeammates.load();
    if (gEsp.load()) {
        for (void *player : snapshotPlayers()) {
            if (showTeammates) {
                if (player == gLocalPlayer.load() || isPawnDead(player)) {
                    continue;
                }
            } else if (!isEnemy(player)) {
                continue;
            }
            Vec3 position = entityPosition(player);
            float distance = 0.0f;
            if (hasLocalPosition) {
                float squared = distanceSq(position, localPosition);
                if (squared > maxDistanceSq) {
                    continue;
                }
                distance = sqrtf(squared);
            }
            Vec3 feet = worldToScreenPoint(camera, position, miWorldToScreenPoint);
            Vec3 head = worldToScreenPoint(camera, Vec3{position.x, position.y + aimBoneOffset(), position.z}, miWorldToScreenPoint);
            entries.push_back(EspEntry{player, position, feet, head, distance, feet.z > 0.0f && head.z > 0.0f});
        }
    }
    static std::atomic<int> espLogFrames{0};
    if (espLogFrames.fetch_add(1) % 300 == 0) {
        FBLOG("esp render cam=%p size=%dx%d players=%zu entries=%zu local=%p",
              camera, width, height, gPlayerList.size(), entries.size(), gLocalPlayer.load());
    }

    glPushMatrix(miGlPushMatrix);
    glLoadPixelMatrix(0.0f, static_cast<float>(width), 0.0f, static_cast<float>(height), miGlLoadPixelMatrix);
    auto rainbow = [&]() {
        float t = static_cast<float>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count() % (2000 / (gRainbowSpeed.load() > 0 ? gRainbowSpeed.load() : 1))) / (2000.0f / (gRainbowSpeed.load() > 0 ? gRainbowSpeed.load() : 1));
        float h=t*6.0f; int i=(int)h; float f=h-i,q=1.0f-f; FeatureColor c{1,0,0,1};
        switch(i%6){case 0:c={1,f,0,1};break;case 1:c={q,1,0,1};break;case 2:c={0,1,f,1};break;case 3:c={0,q,1,1};break;case 4:c={f,0,1,1};break;default:c={1,0,q,1};break;} return c;
    };
    FeatureColor boxColor{gEspBoxColorR.load(), gEspBoxColorG.load(), gEspBoxColorB.load(), 1.0f};
    FeatureColor lineColor{gEspLineColorR.load(), gEspLineColorG.load(), gEspLineColorB.load(), 1.0f};
    FeatureColor textColorBase{gEspTextColorR.load(), gEspTextColorG.load(), gEspTextColorB.load(), 1.0f};
    FeatureColor skelColor{gEspSkeletonColorR.load(), gEspSkeletonColorG.load(), gEspSkeletonColorB.load(), 1.0f};
    if (gRainbowEsp.load()) { boxColor = rainbow(); lineColor = boxColor; skelColor = boxColor; textColorBase = boxColor; }
    float thick = static_cast<float>(gEspThickness.load() > 0 ? gEspThickness.load() : 1);
    float originX = 0.0f;
    float originY = 0.0f;
    lineOriginPoint(gLineOrigin.load(), width, height, originX, originY);
    for (const EspEntry &entry : entries) {
        if (!entry.visible) {
            if (gEspArrows.load()) {
                float dx = entry.feet.x - static_cast<float>(width) * 0.5f;
                float dy = entry.feet.y - static_cast<float>(height) * 0.5f;
                float length = sqrtf(dx * dx + dy * dy);
                if (length <= 0.001f) {
                    dx = entry.world.x - localPosition.x;
                    dy = entry.world.z - localPosition.z;
                    length = sqrtf(dx * dx + dy * dy);
                }
                if (length > 0.001f) {
                    dx /= length;
                    dy /= length;
                    float ax = static_cast<float>(width) * 0.5f + dx * static_cast<float>(width) * 0.42f;
                    float ay = static_cast<float>(height) * 0.5f + dy * static_cast<float>(height) * 0.42f;
                    float px = -dy * 8.0f;
                    float py = dx * 8.0f;
                    glColor(lineColor, miGlColor);
                    glBegin(1, miGlBegin);
                    glVertex3(ax + dx * 12.0f, ay + dy * 12.0f, 0.0f, miGlVertex3);
                    glVertex3(ax + px, ay + py, 0.0f, miGlVertex3);
                    glVertex3(ax + dx * 12.0f, ay + dy * 12.0f, 0.0f, miGlVertex3);
                    glVertex3(ax - px, ay - py, 0.0f, miGlVertex3);
                    glEnd(miGlEnd);
                }
            }
            continue;
        }
        if (gEspLine.load()) {
            glColor(lineColor, miGlColor);
            glBegin(1, miGlBegin);
            for (float t = -thick * 0.5f; t <= thick * 0.5f; t += 1.0f) {
                glVertex3(originX + t, originY, 0.0f, miGlVertex3);
                glVertex3(entry.head.x + t, entry.head.y, 0.0f, miGlVertex3);
            }
            glEnd(miGlEnd);
        }
        float boxHeight = entry.head.y - entry.feet.y;
        float halfWidth = boxHeight * 0.18f;
        if (halfWidth < 4.0f) {
            halfWidth = 4.0f;
        }
        if (halfWidth > 60.0f) {
            halfWidth = 60.0f;
        }
        float left = entry.feet.x - halfWidth;
        float right = entry.feet.x + halfWidth;
        glBegin(1, miGlBegin);
        if (gEspBox.load()) {
            if (gEspOutline.load()) {
                glColor(FeatureColor{0.0f, 0.0f, 0.0f, 0.9f}, miGlColor);
                float o = 1.5f;
                glVertex3(left - o, entry.feet.y - o, 0.0f, miGlVertex3); glVertex3(left - o, entry.head.y + o, 0.0f, miGlVertex3);
                glVertex3(right + o, entry.feet.y - o, 0.0f, miGlVertex3); glVertex3(right + o, entry.head.y + o, 0.0f, miGlVertex3);
                glVertex3(left - o, entry.head.y + o, 0.0f, miGlVertex3); glVertex3(right + o, entry.head.y + o, 0.0f, miGlVertex3);
                glVertex3(left - o, entry.feet.y - o, 0.0f, miGlVertex3); glVertex3(right + o, entry.feet.y - o, 0.0f, miGlVertex3);
            }
            glColor(boxColor, miGlColor);
            for (float t = 0.0f; t < thick; t += 1.0f) {
                glVertex3(left + t, entry.feet.y + t, 0.0f, miGlVertex3); glVertex3(left + t, entry.head.y - t, 0.0f, miGlVertex3);
                glVertex3(right - t, entry.feet.y + t, 0.0f, miGlVertex3); glVertex3(right - t, entry.head.y - t, 0.0f, miGlVertex3);
                glVertex3(left + t, entry.head.y - t, 0.0f, miGlVertex3); glVertex3(right - t, entry.head.y - t, 0.0f, miGlVertex3);
                glVertex3(left + t, entry.feet.y + t, 0.0f, miGlVertex3); glVertex3(right - t, entry.feet.y + t, 0.0f, miGlVertex3);
            }
        }
        if (gEspSkeleton.load() && boxHeight > 8.0f) {
            glColor(skelColor, miGlColor);
            float chestY = entry.feet.y + boxHeight * 0.66f;
            float pelvisY = entry.feet.y + boxHeight * 0.45f;
            float shoulder = halfWidth * 0.8f;
            glVertex3(entry.feet.x, entry.head.y, 0.0f, miGlVertex3);
            glVertex3(entry.feet.x, chestY, 0.0f, miGlVertex3);
            glVertex3(entry.feet.x, chestY, 0.0f, miGlVertex3);
            glVertex3(entry.feet.x, pelvisY, 0.0f, miGlVertex3);
            glVertex3(entry.feet.x, pelvisY, 0.0f, miGlVertex3);
            glVertex3(entry.feet.x, entry.feet.y, 0.0f, miGlVertex3);
            glVertex3(entry.feet.x - shoulder, chestY, 0.0f, miGlVertex3);
            glVertex3(entry.feet.x + shoulder, chestY, 0.0f, miGlVertex3);
            glVertex3(entry.feet.x - shoulder, chestY, 0.0f, miGlVertex3);
            glVertex3(entry.feet.x - halfWidth * 0.6f, pelvisY, 0.0f, miGlVertex3);
            glVertex3(entry.feet.x + shoulder, chestY, 0.0f, miGlVertex3);
            glVertex3(entry.feet.x + halfWidth * 0.6f, pelvisY, 0.0f, miGlVertex3);
        }
        glEnd(miGlEnd);
        if (gEspHealth.load()) {
            int health = healthOf(entry.player);
            int maxHealth = maxHealthOf(entry.player);
            float ratio = maxHealth > 0 ? static_cast<float>(health) / static_cast<float>(maxHealth) : 0.0f;
            if (ratio < 0.0f) ratio = 0.0f;
            if (ratio > 1.0f) ratio = 1.0f;
            float barX = left - 5.0f;
            float barTop = entry.head.y;
            float barBottom = entry.feet.y;
            glColor(FeatureColor{0.2f, 0.2f, 0.2f, 1.0f}, miGlColor);
            glBegin(1, miGlBegin);
            glVertex3(barX, barBottom, 0.0f, miGlVertex3);
            glVertex3(barX - 3.0f, barBottom, 0.0f, miGlVertex3);
            glVertex3(barX, barTop, 0.0f, miGlVertex3);
            glVertex3(barX - 3.0f, barTop, 0.0f, miGlVertex3);
            glVertex3(barX, barTop, 0.0f, miGlVertex3);
            glVertex3(barX - 3.0f, barTop, 0.0f, miGlVertex3);
            glVertex3(barX, barBottom, 0.0f, miGlVertex3);
            glVertex3(barX - 3.0f, barBottom, 0.0f, miGlVertex3);
            glEnd(miGlEnd);
            float fillY = barBottom + (barTop - barBottom) * ratio;
            glColor(FeatureColor{1.0f - ratio, ratio, 0.15f, 1.0f}, miGlColor);
            glBegin(1, miGlBegin);
            glVertex3(barX, barBottom, 0.0f, miGlVertex3);
            glVertex3(barX - 3.0f, barBottom, 0.0f, miGlVertex3);
            glVertex3(barX, fillY, 0.0f, miGlVertex3);
            glVertex3(barX - 3.0f, fillY, 0.0f, miGlVertex3);
            glEnd(miGlEnd);
        }
    }
    if (gEspRadar.load()) {
        float radarX = 90.0f;
        float radarY = 90.0f;
        float radarRadius = 70.0f;
        glColor(FeatureColor{0.0f, 1.0f, 1.0f, 1.0f}, miGlColor);
        glBegin(1, miGlBegin);
        for (int i = 0; i < 24; ++i) {
            float a1 = static_cast<float>(i) * 0.261799f;
            float a2 = static_cast<float>(i + 1) * 0.261799f;
            glVertex3(radarX + cosf(a1) * radarRadius, radarY + sinf(a1) * radarRadius, 0.0f, miGlVertex3);
            glVertex3(radarX + cosf(a2) * radarRadius, radarY + sinf(a2) * radarRadius, 0.0f, miGlVertex3);
        }
        glVertex3(radarX - radarRadius, radarY, 0.0f, miGlVertex3);
        glVertex3(radarX + radarRadius, radarY, 0.0f, miGlVertex3);
        glVertex3(radarX, radarY - radarRadius, 0.0f, miGlVertex3);
        glVertex3(radarX, radarY + radarRadius, 0.0f, miGlVertex3);
        glEnd(miGlEnd);
        float range = gRadarRange.load();
        if (range <= 0.0f) range = 100.0f;
        for (const EspEntry &entry : entries) {
            float dx = entry.world.x - localPosition.x;
            float dz = entry.world.z - localPosition.z;
            float dotX = radarX + dx / range * radarRadius;
            float dotY = radarY + dz / range * radarRadius;
            if (dx * dx + dz * dz > range * range) {
                continue;
            }
            glColor(FeatureColor{1.0f, 0.2f, 0.2f, 1.0f}, miGlColor);
            glBegin(1, miGlBegin);
            glVertex3(dotX - 3.0f, dotY, 0.0f, miGlVertex3);
            glVertex3(dotX + 3.0f, dotY, 0.0f, miGlVertex3);
            glVertex3(dotX, dotY - 3.0f, 0.0f, miGlVertex3);
            glVertex3(dotX, dotY + 3.0f, 0.0f, miGlVertex3);
            glEnd(miGlEnd);
        }
    }

    for (const EspEntry &entry : entries) {
        if (!entry.visible) {
            continue;
        }
        FeatureColor textColor = textColorBase;
        float textHalf = (entry.head.y - entry.feet.y) * 0.18f;
        if (textHalf < 4.0f) textHalf = 4.0f;
        if (textHalf > 60.0f) textHalf = 60.0f;
        float textY = entry.head.y + 6.0f;
        if (gEspName.load()) {
            drawText(entry.head.x - textHalf, textY, 1.0f, textColor, nameOfPlayer(entry.player));
            textY += 9.0f;
        }
        if (gEspHealth.load()) {
            char healthText[32];
            snprintf(healthText, sizeof(healthText), "%d/%d", healthOf(entry.player), maxHealthOf(entry.player));
            drawText(entry.head.x - 12.0f, textY, 1.0f, textColor, healthText);
            textY += 9.0f;
        }
        if (gEspWeapon.load()) {
            drawText(entry.head.x - 12.0f, textY, 1.0f, textColor, weaponNameOf(entry.player));
            textY += 9.0f;
        }
        if (gEspDistanceText.load()) {
            char distanceText[32];
            snprintf(distanceText, sizeof(distanceText), "%dM", static_cast<int>(entry.distance));
            drawText(entry.feet.x - 12.0f, entry.feet.y - 12.0f, 1.0f, textColor, distanceText);
        }
    }
    float centerX = static_cast<float>(width) * 0.5f;
    float centerY = static_cast<float>(height) * 0.5f;
    if (gCrosshair.load()) {
        FeatureColor crossColor{0.0f, 1.0f, 0.0f, 1.0f};
        glColor(crossColor, miGlColor);
        glBegin(1, miGlBegin);
        glVertex3(centerX - 15.0f, centerY, 0.0f, miGlVertex3);
        glVertex3(centerX - 5.0f, centerY, 0.0f, miGlVertex3);
        glVertex3(centerX + 5.0f, centerY, 0.0f, miGlVertex3);
        glVertex3(centerX + 15.0f, centerY, 0.0f, miGlVertex3);
        glVertex3(centerX, centerY - 15.0f, 0.0f, miGlVertex3);
        glVertex3(centerX, centerY - 5.0f, 0.0f, miGlVertex3);
        glVertex3(centerX, centerY + 5.0f, 0.0f, miGlVertex3);
        glVertex3(centerX, centerY + 15.0f, 0.0f, miGlVertex3);
        glEnd(miGlEnd);
    }
    if (gAimFovCircle.load()) {
        float aimFov = gAimFov.load();
        float cameraFov = oldCameraGetFieldOfView != nullptr ? oldCameraGetFieldOfView(camera, method) : 90.0f;
        if (cameraFov < 10.0f || cameraFov > 170.0f) {
            cameraFov = 90.0f;
        }
        float radius = static_cast<float>(height) * 0.5f *
                tanf(aimFov * 0.5f * 3.14159265f / 180.0f) /
                tanf(cameraFov * 0.5f * 3.14159265f / 180.0f);
        if (radius < 10.0f) radius = 10.0f;
        if (radius > static_cast<float>(height) * 0.5f) radius = static_cast<float>(height) * 0.5f;
        FeatureColor circleColor{1.0f, 1.0f, 1.0f, 0.8f};
        glColor(circleColor, miGlColor);
        glBegin(1, miGlBegin);
        const int segments = 48;
        for (int segment = 0; segment < segments; ++segment) {
            float angleA = 2.0f * 3.14159265f * static_cast<float>(segment) / static_cast<float>(segments);
            float angleB = 2.0f * 3.14159265f * static_cast<float>(segment + 1) / static_cast<float>(segments);
            glVertex3(centerX + cosf(angleA) * radius, centerY + sinf(angleA) * radius, 0.0f, miGlVertex3);
            glVertex3(centerX + cosf(angleB) * radius, centerY + sinf(angleB) * radius, 0.0f, miGlVertex3);
        }
        glEnd(miGlEnd);
    }
    if (gFpsCounter.load()) {
        static std::chrono::steady_clock::time_point lastFpsTime = std::chrono::steady_clock::now();
        static int fpsFrames = 0;
        static int fpsValue = 0;
        ++fpsFrames;
        std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
        float elapsed = std::chrono::duration_cast<std::chrono::duration<float>>(now - lastFpsTime).count();
        if (elapsed >= 0.5f) {
            fpsValue = static_cast<int>(static_cast<float>(fpsFrames) / elapsed);
            fpsFrames = 0;
            lastFpsTime = now;
        }
        char fpsText[32];
        snprintf(fpsText, sizeof(fpsText), "FPS %d", fpsValue);
        drawText(12.0f, static_cast<float>(height) - 22.0f, 1.2f, FeatureColor{0.6f, 1.0f, 0.6f, 1.0f}, fpsText);
    }
    if (gWatermark.load()) {
        drawText(12.0f, static_cast<float>(height) - 40.0f, 1.2f, FeatureColor{1.0f, 0.8f, 0.2f, 1.0f}, "KUBOOM MOD");
    }
    glPopMatrix(miGlPopMatrix);
}

void restoreWeaponState(void *weapon) {
    if (weapon == nullptr) {
        return;
    }
    std::lock_guard<std::mutex> lock(gBackupMutex);
    auto it = gWeaponBackups.find(weapon);
    if (it == gWeaponBackups.end()) {
        return;
    }
    const WeaponBackup &b = it->second;
    char *w = static_cast<char *>(weapon);
    setObscuredInt(w + 0x2F8, b.clip);
    setObscuredInt(w + 0x304, b.reserve);
    memcpy(w + 0x39C, b.recoil, 24);
    memcpy(w + 0x3A8, b.spreadExtra, 24);
    *reinterpret_cast<float *>(w + 0x114) = b.spreadA;
    *reinterpret_cast<float *>(w + 0x314) = b.spreadB;
    *reinterpret_cast<float *>(w + 0x320) = b.fireA;
    *reinterpret_cast<float *>(w + 0x324) = b.fireB;
    *reinterpret_cast<float *>(w + 0x230) = b.reload;
    *reinterpret_cast<bool *>(w + 0x330) = b.silenced;
    *reinterpret_cast<short *>(w + 0x32A) = b.currentDamage;
    gWeaponBackups.erase(it);
}

void weaponUpdate(void *instance, const MethodInfo *method) {
    if (oldWeaponUpdate != nullptr) {
        oldWeaponUpdate(instance, method);
    }
    if (instance == nullptr) {
        return;
    }
    char *weapon = static_cast<char *>(instance);
    bool any = gInfiniteAmmo.load() || gNoRecoil.load() || gNoSpread.load() ||
               gRapidFire.load() || gFastReload.load() || gAlwaysSilenced.load() ||
               gWeaponDamageMultiplier.load() > 1.0f;
    if (!any) {
        restoreWeaponState(instance);
        return;
    }
    {
        std::lock_guard<std::mutex> lock(gBackupMutex);
        if (gWeaponBackups.find(instance) == gWeaponBackups.end()) {
            WeaponBackup b{};
            int32_t clipKey = *reinterpret_cast<int32_t *>(weapon + 0x300);
            int32_t reserveKey = *reinterpret_cast<int32_t *>(weapon + 0x30C);
            b.clip = *reinterpret_cast<int32_t *>(weapon + 0x2F8) ^ clipKey;
            b.reserve = *reinterpret_cast<int32_t *>(weapon + 0x304) ^ reserveKey;
            b.fireA = *reinterpret_cast<float *>(weapon + 0x320);
            b.fireB = *reinterpret_cast<float *>(weapon + 0x324);
            b.reload = *reinterpret_cast<float *>(weapon + 0x230);
            b.spreadA = *reinterpret_cast<float *>(weapon + 0x114);
            b.spreadB = *reinterpret_cast<float *>(weapon + 0x314);
            b.silenced = *reinterpret_cast<bool *>(weapon + 0x330);
            b.baseDamage = *reinterpret_cast<short *>(weapon + 0x328);
            b.currentDamage = *reinterpret_cast<short *>(weapon + 0x32A);
            memcpy(b.recoil, weapon + 0x39C, 24);
            memcpy(b.spreadExtra, weapon + 0x3A8, 24);
            gWeaponBackups[instance] = b;
        }
    }
    if (gInfiniteAmmo.load()) {
        setObscuredInt(weapon + 0x2F8, 9999);
        setObscuredInt(weapon + 0x304, 999);
    }
    if (gNoRecoil.load()) {
        memset(weapon + 0x39C, 0, 24);
    }
    if (gNoSpread.load()) {
        *reinterpret_cast<float *>(weapon + 0x114) = 0.0f;
        *reinterpret_cast<float *>(weapon + 0x314) = 0.0f;
        memset(weapon + 0x39C, 0, 24);
        memset(weapon + 0x3A8, 0, 24);
    }
    if (gRapidFire.load()) {
        *reinterpret_cast<float *>(weapon + 0x320) = 0.1f;
        *reinterpret_cast<float *>(weapon + 0x324) = 0.1f;
    }
    if (gFastReload.load()) {
        *reinterpret_cast<float *>(weapon + 0x230) = 20.0f;
    }
    if (gAlwaysSilenced.load()) {
        *reinterpret_cast<bool *>(weapon + 0x330) = true;
    }
    float multiplier = gWeaponDamageMultiplier.load();
    if (multiplier > 1.0f) {
        short base = *reinterpret_cast<short *>(weapon + 0x328);
        int scaled = static_cast<int>(static_cast<float>(base) * multiplier);
        if (scaled > 32767) scaled = 32767;
        if (scaled < -32768) scaled = -32768;
        *reinterpret_cast<short *>(weapon + 0x32A) = static_cast<short>(scaled);
    } else {
        std::lock_guard<std::mutex> lock(gBackupMutex);
        auto it = gWeaponBackups.find(instance);
        if (it != gWeaponBackups.end()) {
            *reinterpret_cast<short *>(weapon + 0x32A) = it->second.currentDamage;
        }
    }
}

void ccMove(void *controller, Vec3 motion, const MethodInfo *method) {
    if (controller != nullptr && controller == gLocalCharacterController.load()) {
        float multiplier = gSpeedMultiplier.load();
        if (multiplier > 0.0f && multiplier != 1.0f) {
            motion.x *= multiplier;
            motion.z *= multiplier;
        }
        if (gSuperJump.load() && motion.y > 0.0f) {
            motion.y *= gJumpMultiplier.load();
        }
        if (gClimbJumping.load() && gLocalPlayer.load() != nullptr) {
            bool pressingJump = *reinterpret_cast<const bool *>(static_cast<const char *>(gLocalPlayer.load()) + 0x3B0);
            if (pressingJump) {
                motion.y = 0.35f;
            }
        }
        if (gFlyHack.load()) {
            float fly = gFlySpeed.load();
            if (fly > 0.0f) {
                motion.y = fly;
            }
        }
    }
    if (oldCCMove != nullptr) {
        oldCCMove(controller, motion, method);
    }
}

bool ccGrounded(void *controller, const MethodInfo *method) {
    if (gFlyHack.load() && controller == gLocalCharacterController.load()) {
        return false;
    }
    return oldCCGrounded != nullptr ? oldCCGrounded(controller, method) : false;
}

void acInjectionStart(void *t, void *cb, const MethodInfo *method) {
    if (gAntiCheatBypass.load()) {
        return;
    }
    if (oldInjectionStart != nullptr) {
        oldInjectionStart(t, cb, method);
    }
}

void acInjectionDetected(void *t, const MethodInfo *method) {
    if (gAntiCheatBypass.load()) {
        return;
    }
    if (oldInjectionDetected != nullptr) {
        oldInjectionDetected(t, method);
    }
}

void acInjectionAssemblyLoaded(void *t, void *s, void *a, const MethodInfo *method) {
    if (gAntiCheatBypass.load()) {
        return;
    }
    if (oldInjectionAssemblyLoaded != nullptr) {
        oldInjectionAssemblyLoaded(t, s, a, method);
    }
}

bool acInjectionFind(void *t, const MethodInfo *method) {
    if (gAntiCheatBypass.load()) {
        return false;
    }
    return oldInjectionFind != nullptr ? oldInjectionFind(t, method) : false;
}

bool acAssemblyAllowed(void *t, void *a, const MethodInfo *method) {
    if (gAntiCheatBypass.load()) {
        return true;
    }
    return oldAssemblyAllowed != nullptr ? oldAssemblyAllowed(t, a, method) : true;
}

int acAssemblyHash(void *t, void *a, const MethodInfo *method) {
    if (gAntiCheatBypass.load()) {
        return 0;
    }
    return oldAssemblyHash != nullptr ? oldAssemblyHash(t, a, method) : 0;
}

void acObscuredStart(void *t, void *cb, const MethodInfo *method) {
    if (gAntiCheatBypass.load()) {
        return;
    }
    if (oldObscuredStart != nullptr) {
        oldObscuredStart(t, cb, method);
    }
}

void acObscuredDetected(void *t, const MethodInfo *method) {
    if (gAntiCheatBypass.load()) {
        return;
    }
    if (oldObscuredDetected != nullptr) {
        oldObscuredDetected(t, method);
    }
}

void acSpeedStart(void *t, void *cb, float a, unsigned char b, int c, const MethodInfo *method) {
    if (gAntiCheatBypass.load()) {
        return;
    }
    if (oldSpeedStart != nullptr) {
        oldSpeedStart(t, cb, a, b, c, method);
    }
}

void acWallStart(void *t, void *cb, void *pos, const MethodInfo *method) {
    if (gAntiCheatBypass.load()) {
        return;
    }
    if (oldWallStart != nullptr) {
        oldWallStart(t, cb, pos, method);
    }
}

void acWallInit(void *t, const MethodInfo *method) {
    if (gAntiCheatBypass.load()) {
        return;
    }
    if (oldWallInit != nullptr) {
        oldWallInit(t, method);
    }
}

void acWallDetect(void *t, const MethodInfo *method) {
    if (gAntiCheatBypass.load()) {
        return;
    }
    if (oldWallDetect != nullptr) {
        oldWallDetect(t, method);
    }
}

void acacmSlow(void *t, const MethodInfo *method) {
    if (gAntiCheatBypass.load()) {
        return;
    }
    if (oldacmSlow != nullptr) {
        oldacmSlow(t, method);
    }
}

void acacmMy(void *t, const MethodInfo *method) {
    if (gAntiCheatBypass.load()) {
        return;
    }
    if (oldacmMy != nullptr) {
        oldacmMy(t, method);
    }
}

void acacmStatic(const MethodInfo *method) {
    if (gAntiCheatBypass.load()) {
        return;
    }
    if (oldacmStatic != nullptr) {
        oldacmStatic(method);
    }
}

void acacmPrepare(const MethodInfo *method) {
    if (gAntiCheatBypass.load()) {
        return;
    }
    if (oldacmPrepare != nullptr) {
        oldacmPrepare(method);
    }
}

void acBanned(void *t, int reason, const MethodInfo *method) {
    if (gAntiCheatBypass.load()) {
        return;
    }
    if (oldBanned != nullptr) {
        oldBanned(t, reason, method);
    }
}

bool acSkinTrue(void *instance, const MethodInfo *method) {
    if (gUnlockedSkins.load()) {
        return true;
    }
    return oldSkinHasItem != nullptr ? oldSkinHasItem(instance, method) : false;
}

Il2CppString *spoofMd5Str(Il2CppString *input, const MethodInfo *method) {
    if (!gDeviceSpoof.load()) {
        return origSpoofMd5Str != nullptr ? origSpoofMd5Str(input, method) : Il2CppString::Create("a1b2c3d4e5f60718293a4b5c6d7e8f90");
    }
    return Il2CppString::Create("a1b2c3d4e5f60718293a4b5c6d7e8f90");
}

Il2CppString *spoofMd5Obj(void *input, bool javaDot, const MethodInfo *method) {
    if (!gDeviceSpoof.load()) {
        return origSpoofMd5Obj != nullptr ? origSpoofMd5Obj(input, javaDot, method) : Il2CppString::Create("a1b2c3d4e5f60718293a4b5c6d7e8f90");
    }
    return Il2CppString::Create("a1b2c3d4e5f60718293a4b5c6d7e8f90");
}

bool spoofBarkDogEat(const MethodInfo *method) {
    if (!gDeviceSpoof.load()) {
        return origSpoofBarkDogEat != nullptr ? origSpoofBarkDogEat(method) : true;
    }
    return true;
}

jobject spoofCallStaticV(JNIEnv *env, jclass clazz, jmethodID mid, va_list args) {
    if (gDeviceSpoof.load() && mid == gMidGetString && env != nullptr) {
        va_list peek;
        va_copy(peek, args);
        va_arg(peek, jobject);
        jstring key = va_arg(peek, jstring);
        va_end(peek);
        if (key != nullptr) {
            const char *text = env->GetStringUTFChars(key, nullptr);
            bool isAndroidId = text != nullptr && strcmp(text, "android_id") == 0;
            if (text != nullptr) {
                env->ReleaseStringUTFChars(key, text);
            }
            if (isAndroidId) {
                return env->NewStringUTF("0000000000000000");
            }
        }
    }
    return gOrigCallStaticV != nullptr ? gOrigCallStaticV(env, clazz, mid, args) : nullptr;
}

jobject spoofCallObjectV(JNIEnv *env, jobject object, jmethodID mid, va_list args) {
    if (gDeviceSpoof.load() && env != nullptr) {
        if (mid == gMidGetDeviceId || mid == gMidGetImei0 || mid == gMidGetImei1 || mid == gMidGetMeid) {
            return env->NewStringUTF("000000000000000");
        }
        if (gMidGetGaid != nullptr && mid == gMidGetGaid) {
            return env->NewStringUTF("00000000-0000-0000-0000-000000000000");
        }
    }
    return gOrigCallObjectV != nullptr ? gOrigCallObjectV(env, object, mid, args) : nullptr;
}

void installJniSpoofHooks(JNIEnv *env) {
    if (gJniSpoofInstalled.load() || env == nullptr) {
        return;
    }
    jclass secureClass = env->FindClass("android/provider/Settings$Secure");
    if (secureClass != nullptr) {
        gMidGetString = env->GetStaticMethodID(secureClass, "getString",
                "(Landroid/content/ContentResolver;Ljava/lang/String;)Ljava/lang/String;");
        env->DeleteLocalRef(secureClass);
    }
    env->ExceptionClear();
    jclass telephonyClass = env->FindClass("android/telephony/TelephonyManager");
    if (telephonyClass != nullptr) {
        gMidGetDeviceId = env->GetMethodID(telephonyClass, "getDeviceId", "()Ljava/lang/String;");
        env->ExceptionClear();
        gMidGetImei0 = env->GetMethodID(telephonyClass, "getImei", "()Ljava/lang/String;");
        env->ExceptionClear();
        gMidGetImei1 = env->GetMethodID(telephonyClass, "getImei", "(I)Ljava/lang/String;");
        env->ExceptionClear();
        gMidGetMeid = env->GetMethodID(telephonyClass, "getMeid", "()Ljava/lang/String;");
        env->ExceptionClear();
        env->DeleteLocalRef(telephonyClass);
    }
    jclass gaidClass = env->FindClass("com/google/android/gms/ads/identifier/AdvertisingIdClient$Info");
    if (gaidClass != nullptr) {
        gMidGetGaid = env->GetMethodID(gaidClass, "getId", "()Ljava/lang/String;");
        env->DeleteLocalRef(gaidClass);
    }
    env->ExceptionClear();
    void **table = *reinterpret_cast<void ***>(env);
    if (table != nullptr) {
        void *callObjectV = table[35];
        void *callStaticV = table[115];
        if (callObjectV != nullptr) {
            DobbyHook(callObjectV, reinterpret_cast<void *>(spoofCallObjectV),
                      reinterpret_cast<void **>(&gOrigCallObjectV));
        }
        if (callStaticV != nullptr) {
            DobbyHook(callStaticV, reinterpret_cast<void *>(spoofCallStaticV),
                      reinterpret_cast<void **>(&gOrigCallStaticV));
        }
    }
    gJniSpoofInstalled.store(true);
}

void installDeviceSpoofHooks() {
    if (gDeviceSpoofInstalled.load() || !gFunctionsResolved.load()) {
        return;
    }
    if (gVm != nullptr) {
        JNIEnv *env = nullptr;
        if (gVm->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6) == JNI_OK && env != nullptr) {
            installJniSpoofHooks(env);
        }
    }
    void *md5Str = Il2CppGetMethodOffset(kGameImage, "", "AuxFunc", "GetMD5", 1);
    if (md5Str != nullptr) {
        DobbyHook(md5Str, reinterpret_cast<void *>(spoofMd5Str), reinterpret_cast<void **>(&origSpoofMd5Str));
    }
    void *md5Obj = Il2CppGetMethodOffset(kGameImage, "", "AuxFunc", "GetMD5", 2);
    if (md5Obj != nullptr) {
        DobbyHook(md5Obj, reinterpret_cast<void *>(spoofMd5Obj), reinterpret_cast<void **>(&origSpoofMd5Obj));
    }
    void *barkDog = Il2CppGetMethodOffset(kGameImage, "com.nbsh", "BarkDog", "Eat", 0);
    if (barkDog != nullptr) {
        DobbyHook(barkDog, reinterpret_cast<void *>(spoofBarkDogEat), reinterpret_cast<void **>(&origSpoofBarkDogEat));
    }
    gDeviceSpoofInstalled.store(true);
}

}  // namespace

namespace injectarmplus {

void installGameHooks(JavaVM *vm) {
    gVm = vm;
    if (gInstallerStarted.exchange(true)) {
        return;
    }
    pthread_t thread;
    if (pthread_create(&thread, nullptr, gameHookThread, nullptr) != 0) {
        ALOGD("game hook thread start failed");
    }
}

void applyFeatureChange(int feature, bool enabled, int value) {
    auto setColor = [](std::atomic<float> &r, std::atomic<float> &g, std::atomic<float> &b, int packedValue) {
        int packed = packedValue & 0xFFFFFF;
        r.store(static_cast<float>((packed >> 16) & 0xFF) / 255.0f);
        g.store(static_cast<float>((packed >> 8) & 0xFF) / 255.0f);
        b.store(static_cast<float>(packed & 0xFF) / 255.0f);
    };
    if (feature < 0 || feature >= FeatureCount) {
        return;
    }
    switch (feature) {
        case FeatureNoDeath:
            gNoDeath.store(enabled);
            if (enabled) requestHooks(kHookDamage | kHookDie);
            break;
        case FeatureInfiniteAmmo:
            gInfiniteAmmo.store(enabled);
            if (enabled) requestHooks(kHookWeaponUpdate);
            break;
        case FeatureNoRecoil:
            gNoRecoil.store(enabled);
            if (enabled) requestHooks(kHookWeaponUpdate);
            break;
        case FeatureNoSpread:
            gNoSpread.store(enabled);
            if (enabled) requestHooks(kHookWeaponUpdate | kHookLocalUpdate);
            break;
        case FeatureFastReload:
            gFastReload.store(enabled);
            if (enabled) requestHooks(kHookWeaponUpdate);
            break;
        case FeatureNoFallDamage:
            gNoFallDamage.store(enabled);
            if (enabled) requestHooks(kHookLocalUpdate);
            break;
        case FeatureSuperJump:
            gSuperJump.store(enabled);
            if (enabled) requestHooks(kHookMove);
            break;
        case FeatureSpeedMultiplier:
            gSpeedMultiplier.store(value > 0 ? value / 10.0f : 1.0f);
            if (value > 0) requestHooks(kHookSpeed | kHookMove);
            break;
        case FeatureDamageMultiplier:
            gDamageMultiplier.store(value > 0 ? value / 10.0f : 1.0f);
            if (value > 0) requestHooks(kHookDamageMul);
            break;
        case FeatureWeaponDamage:
            gWeaponDamageMultiplier.store(value > 0 ? value / 10.0f : 1.0f);
            if (value > 0) requestHooks(kHookWeaponUpdate);
            break;
        case FeatureEsp:
            gEsp.store(enabled);
            if (enabled) requestHooks(kHookFire | kHookPlayerUpdate | kHookLocalUpdate | kHookPlayerSerialize | kHookEnemyLate | kHookBot);
            break;
        case FeatureAimbot:
            gAimbot.store(enabled);
            if (enabled) requestHooks(kHookPlayerUpdate | kHookLocalUpdate | kHookPlayerSerialize | kHookCreateShot | kHookEnemyLate | kHookBot);
            break;
        case FeatureRapidFire:
            gRapidFire.store(enabled);
            if (enabled) requestHooks(kHookWeaponUpdate);
            break;
        case FeatureAlwaysSilenced:
            gAlwaysSilenced.store(enabled);
            if (enabled) requestHooks(kHookWeaponUpdate);
            break;
        case FeatureAutoRespawn:
            gAutoRespawn.store(enabled);
            if (enabled) requestHooks(kHookLocalUpdate);
            break;
        case FeatureFlyHack:
            gFlyHack.store(enabled);
            if (enabled) requestHooks(kHookMove | kHookGrounded);
            break;
        case FeatureClimbJumping:
            gClimbJumping.store(enabled);
            if (enabled) requestHooks(kHookMove | kHookLocalUpdate);
            break;
        case FeatureFlySpeed:
            gFlySpeed.store(value > 1 ? (value - 1) / 10.0f : 0.0f);
            if (value > 0) requestHooks(kHookMove);
            break;

        case FeatureAntiCheatBypass:
            gAntiCheatBypass.store(enabled);
            if (enabled) requestHooks(kHookAntiCheat);
            break;
        case FeatureUnlockedSkins:
            gUnlockedSkins.store(enabled);
            if (enabled) requestHooks(kHookSkin);
            break;

        case FeatureUnderground:
            gUnderground.store(enabled);
            if (enabled) requestHooks(kHookPlayerUpdate);
            break;
        case FeatureAutoFireAim:
            gAutoFireAim.store(enabled);
            if (enabled) requestHooks(kHookLocalUpdate | kHookPlayerUpdate | kHookPlayerSerialize);
            break;
        case FeatureEspDistance:
            gEspDistance.store(value > 0 ? static_cast<float>(value) : 500.0f);
            if (enabled) requestHooks(kHookFire | kHookPlayerUpdate | kHookLocalUpdate);
            break;
        case FeatureAimDistance:
            gAimDistance.store(value > 0 ? static_cast<float>(value) : 500.0f);
            break;
        case FeatureAutoFireDelay:
            gAutoFireDelay.store(value > 0 ? static_cast<float>(value) / 100.0f : 0.1f);
            break;
        case FeatureJumpMultiplier:
            gJumpMultiplier.store(value > 0 ? static_cast<float>(value) : 2.5f);
            if (enabled) requestHooks(kHookMove);
            break;
        case FeatureUndergroundDepth:
            gUndergroundDepth.store(value > 0 ? static_cast<float>(value) : 30.0f);
            if (enabled) requestHooks(kHookPlayerUpdate);
            break;
        case FeatureAimBone:
            gAimBone.store(value);
            break;
        case FeatureEspLine:
            gEspLine.store(enabled);
            if (enabled) requestHooks(kHookFire | kHookPlayerUpdate | kHookLocalUpdate);
            break;
        case FeatureEspBox:
            gEspBox.store(enabled);
            if (enabled) requestHooks(kHookFire | kHookPlayerUpdate | kHookLocalUpdate);
            break;
        case FeatureSilentAim360:
            gSilentAim360.store(enabled);
            if (enabled) requestHooks(kHookCreateShot);
            break;
        case FeatureSilentAimScreen:
            gSilentAimScreen.store(enabled);
            if (enabled) requestHooks(kHookCreateShot);
            break;
        case FeatureSilentAimLos:
            gSilentAimLos.store(enabled);
            break;
        case FeatureAimFov:
            gAimFov.store(value > 0 ? static_cast<float>(value) : 180.0f);
            break;
        case FeatureScreenRadius:
            gScreenRadius.store(value > 0 ? static_cast<float>(value) : 150.0f);
            break;
        case FeatureEspName:
        case FeatureEspHealth:
        case FeatureEspWeapon:
        case FeatureEspSkeleton:
        case FeatureEspDistanceText:
        case FeatureEspRadar:
        case FeatureEspArrows:
        case FeatureEspOutline:
        case FeatureLineOrigin:
            switch (feature) {
                case FeatureEspName: gEspName.store(enabled); break;
                case FeatureEspHealth: gEspHealth.store(enabled); break;
                case FeatureEspWeapon: gEspWeapon.store(enabled); break;
                case FeatureEspSkeleton: gEspSkeleton.store(enabled); break;
                case FeatureEspDistanceText: gEspDistanceText.store(enabled); break;
                case FeatureEspRadar: gEspRadar.store(enabled); break;
                case FeatureEspArrows: gEspArrows.store(enabled); break;
                case FeatureEspOutline: gEspOutline.store(enabled); break;
                case FeatureLineOrigin: gLineOrigin.store(value); break;
                default: break;
            }
            requestHooks(kHookFire | kHookPlayerUpdate | kHookLocalUpdate | kHookPlayerSerialize | kHookEnemyLate | kHookBot);
            break;
        case FeatureRadarRange:
            gRadarRange.store(value > 0 ? static_cast<float>(value) : 100.0f);
            break;
        case FeatureChams:
            gChams.store(enabled);
            if (enabled) {
                requestHooks(kHookLocalUpdate | kHookPlayerLate | kHookEnemyLate | kHookBot);
            } else {
                restoreAllRendererMaterials();
            }
            break;
        case FeatureDeviceSpoof:
            gDeviceSpoof.store(enabled);
            if (enabled && gFunctionsResolved.load()) {
                installDeviceSpoofHooks();
            }
            break;
        case FeatureEspTeammates:
            gEspTeammates.store(enabled);
            if (enabled) requestHooks(kHookFire | kHookPlayerUpdate | kHookLocalUpdate | kHookPlayerSerialize | kHookEnemyLate | kHookBot);
            break;
        case FeatureAimFovCircle:
            gAimFovCircle.store(enabled);
            if (enabled) requestHooks(kHookFire);
            break;
        case FeatureAimSmoothing:
            gAimSmoothing.store(value > 0 ? value : 1);
            if (value > 1) requestHooks(kHookPlayerUpdate | kHookLocalUpdate | kHookPlayerSerialize | kHookEnemyLate | kHookBot);
            break;
        case FeatureCrosshair:
            gCrosshair.store(enabled);
            if (enabled) requestHooks(kHookFire);
            break;
        case FeatureFpsCounter:
            gFpsCounter.store(enabled);
            if (enabled) requestHooks(kHookFire);
            break;
        case FeatureWatermark:
            gWatermark.store(enabled);
            if (enabled) requestHooks(kHookFire);
            break;
        case FeatureFovChanger:
            gFovChanger.store(value > 0 ? value : 0);
            if (value > 0) requestHooks(kHookCameraFov | kHookFire);
            break;
        case FeatureEspBoxColor: setColor(gEspBoxColorR, gEspBoxColorG, gEspBoxColorB, value); return;
        case FeatureEspLineColor: setColor(gEspLineColorR, gEspLineColorG, gEspLineColorB, value); return;
        case FeatureEspTextColor: setColor(gEspTextColorR, gEspTextColorG, gEspTextColorB, value); return;
        case FeatureEspSkeletonColor: setColor(gEspSkeletonColorR, gEspSkeletonColorG, gEspSkeletonColorB, value); return;
        case FeatureEspThickness: gEspThickness.store(std::max(1, std::min(5, value))); return;
        case FeatureChamsWalls: gChamsWalls.store(enabled); restoreAllRendererMaterials(); return;
        case FeatureChamsRainbow: gChamsRainbow.store(enabled); return;
        case FeatureChamsAlpha: gChamsAlpha.store(std::max(10, std::min(100, value))); restoreAllRendererMaterials(); return;
        case FeatureChamsColor: setColor(gChamsColorR, gChamsColorG, gChamsColorB, value); restoreAllRendererMaterials(); return;
        case FeatureChamsTeammates: gChamsTeammates.store(enabled); return;
        case FeatureChamsStyle: gChamsStyle.store(std::max(0, std::min(5, value))); restoreAllRendererMaterials(); return;
        case FeatureChamsWallColor: setColor(gChamsWallR, gChamsWallG, gChamsWallB, value); restoreAllRendererMaterials(); return;
        case FeatureChamsShowVisible: gChamsShowVisible.store(enabled); restoreAllRendererMaterials(); return;
        case FeatureChamsShowWall: gChamsShowWall.store(enabled); restoreAllRendererMaterials(); return;
        case FeatureChamsGlow: gChamsGlow.store(std::max(0, std::min(100, value))); restoreAllRendererMaterials(); return;
        case FeatureChamsDistance: gChamsDistance.store(std::max(1, std::min(500, value))); return;
        case FeatureRainbowEsp: gRainbowEsp.store(enabled); return;
        case FeatureRainbowSpeed: gRainbowSpeed.store(std::max(1, std::min(10, value))); return;
        case FeatureGlChams:
            gGlChams.store(enabled);
            if (enabled) installGlChamsHooks();
            return;
        case FeatureGlWireframe:
            gGlWireframe.store(enabled);
            if (enabled) installGlChamsHooks();
            return;
        case FeatureGlOutline:
            gGlOutline.store(enabled);
            if (enabled) installGlChamsHooks();
            return;
        case FeatureGlWidth:
            gGlWidth.store(std::max(1, std::min(20, value)));
            return;
        case FeatureGlShader:
            gGlShader.store(value);
            return;
        case FeatureGlDumpShaders:
            gGlDumpShaders.store(enabled);
            if (enabled) {
                installGlChamsHooks();
                {
                    std::lock_guard<std::mutex> lock(gGlShaderMutex);
                    loadGlShaderListLocked();
                    FBLOG("GL shader list count=%zu dump=%d", gGlShaderList.size(), gGlDumpShaders.load() ? 1 : 0);
                    if (!gGlShaderList.empty()) FBLOG("GL shader first=%s", gGlShaderList.front().c_str());
                }
            }
            return;
        case FeatureGlStyle:
            gGlMode.store(std::max(0, std::min(8, value)));
            if (value > 0) installGlChamsHooks();
            return;
        case FeatureGlShowVisible: gGlShowVisible.store(enabled); return;
        case FeatureGlShowHidden: gGlShowHidden.store(enabled); return;
        case FeatureGlVisColor: setColor(gGlVisR, gGlVisG, gGlVisB, value); return;
        case FeatureGlHidColor: setColor(gGlHidR, gGlHidG, gGlHidB, value); return;
        case FeatureGlAlpha: gGlAlpha.store(std::max(10, std::min(100, value))); return;
        case FeatureGlRainbow: gGlRainbow.store(enabled); return;
        case FeatureGlPulse: gGlPulse.store(enabled); return;
        case FeatureGlOutlineColor: setColor(gGlOutR, gGlOutG, gGlOutB, value); return;
        case FeatureGlOutlineWidth: gGlOutlineWidth.store(std::max(1, std::min(20, value))); return;
        case FeatureGlNoDepth: gGlNoDepth.store(enabled); return;
        case FeatureGlRainbowSpeed: gGlRainbowSpeed.store(std::max(1, std::min(20, value))); return;
        case FeatureGlPulseSpeed: gGlPulseSpeed.store(std::max(1, std::min(20, value))); return;
    }
}

bool getFeatureBool(int feature) {
    switch (feature) {
        case FeatureNoDeath: return gNoDeath.load();
        case FeatureInfiniteAmmo: return gInfiniteAmmo.load();
        case FeatureNoRecoil: return gNoRecoil.load();
        case FeatureNoSpread: return gNoSpread.load();
        case FeatureFastReload: return gFastReload.load();
        case FeatureNoFallDamage: return gNoFallDamage.load();
        case FeatureSuperJump: return gSuperJump.load();
        case FeatureEsp: return gEsp.load();
        case FeatureAimbot: return gAimbot.load();
        case FeatureRapidFire: return gRapidFire.load();
        case FeatureAlwaysSilenced: return gAlwaysSilenced.load();
        case FeatureAutoRespawn: return gAutoRespawn.load();
        case FeatureFlyHack: return gFlyHack.load();
        case FeatureClimbJumping: return gClimbJumping.load();
        case FeatureAntiCheatBypass: return gAntiCheatBypass.load();
        case FeatureUnlockedSkins: return gUnlockedSkins.load();
        case FeatureUnderground: return gUnderground.load();
        case FeatureAutoFireAim: return gAutoFireAim.load();
        case FeatureEspLine: return gEspLine.load();
        case FeatureEspBox: return gEspBox.load();
        case FeatureSilentAim360: return gSilentAim360.load();
        case FeatureSilentAimScreen: return gSilentAimScreen.load();
        case FeatureSilentAimLos: return gSilentAimLos.load();
        case FeatureEspName: return gEspName.load();
        case FeatureEspHealth: return gEspHealth.load();
        case FeatureEspWeapon: return gEspWeapon.load();
        case FeatureEspSkeleton: return gEspSkeleton.load();
        case FeatureEspDistanceText: return gEspDistanceText.load();
        case FeatureEspRadar: return gEspRadar.load();
        case FeatureChams: return gChams.load();
        case FeatureDeviceSpoof: return gDeviceSpoof.load();
        case FeatureEspArrows: return gEspArrows.load();
        case FeatureEspOutline: return gEspOutline.load();
        case FeatureEspTeammates: return gEspTeammates.load();
        case FeatureAimFovCircle: return gAimFovCircle.load();
        case FeatureCrosshair: return gCrosshair.load();
        case FeatureFpsCounter: return gFpsCounter.load();
        case FeatureWatermark: return gWatermark.load();
        case FeatureChamsWalls: return gChamsWalls.load();
        case FeatureChamsRainbow: return gChamsRainbow.load();
        case FeatureChamsTeammates: return gChamsTeammates.load();
        case FeatureRainbowEsp: return gRainbowEsp.load();
        case FeatureGlChams: return gGlChams.load();
        case FeatureGlWireframe: return gGlWireframe.load();
        case FeatureGlOutline: return gGlOutline.load();
        case FeatureGlDumpShaders: return gGlDumpShaders.load();
        case FeatureGlShowVisible: return gGlShowVisible.load();
        case FeatureGlShowHidden: return gGlShowHidden.load();
        case FeatureGlRainbow: return gGlRainbow.load();
        case FeatureGlPulse: return gGlPulse.load();
        case FeatureChamsShowVisible: return gChamsShowVisible.load();
        case FeatureChamsShowWall: return gChamsShowWall.load();
        case FeatureGlNoDepth: return gGlNoDepth.load();
        default: return false;
    }
}

std::string getGlShaders() {
    std::lock_guard<std::mutex> lock(gGlShaderMutex);
    static size_t lastLogged = static_cast<size_t>(-1);
    loadGlShaderListLocked();
    if (gGlShaderList.size() != lastLogged) {
        lastLogged = gGlShaderList.size();
        FBLOG("GL shader list count=%zu dump=%d", lastLogged, gGlDumpShaders.load() ? 1 : 0);
        if (!gGlShaderList.empty()) {
            FBLOG("GL shader first=%s", gGlShaderList.front().c_str());
        }
    }
    if (gGlShaderList.empty()) {
        return "";
    }
    std::string out;
    for (const std::string &name : gGlShaderList) {
        out += name;
        out += '\n';
    }
    return out;
}

}  // namespace injectarmplus
