#include "GameFeatureHook.h"

#include "../Dobby/dobby.h"
#include "../Log.h"
#include "../SDK/Unity/Il2Cpp.h"
#include "../Utils/FbLog.h"

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <pthread.h>
#include <unistd.h>
#include <vector>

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
    FeatureSpinBot = 18,
    FeatureSpinSpeed = 19,
    FeatureGiantEnemy = 20,
    FeatureGiantSize = 21,
    FeatureAntiCheatBypass = 22,
    FeatureUnlockedSkins = 23,
    FeatureTeleKill = 24,
    FeatureUnderground = 25,
    FeatureAutoFireAim = 26,
    FeatureKillfeedSpoofer = 27,
    FeatureTeleportPlayer = 28,
    FeatureCount = 29,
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
std::atomic<bool> gSpinBot(false);
std::atomic<bool> gGiantEnemy(false);
std::atomic<bool> gAntiCheatBypass(false);
std::atomic<bool> gUnlockedSkins(false);
std::atomic<bool> gTeleKill(false);
std::atomic<bool> gUnderground(false);
std::atomic<bool> gAutoFireAim(false);
std::atomic<bool> gKillfeedSpoofer(false);
std::atomic<bool> gTeleportPlayer(false);
std::atomic<float> gSpeedMultiplier(1.0f);
std::atomic<float> gDamageMultiplier(1.0f);
std::atomic<float> gWeaponDamageMultiplier(1.0f);
std::atomic<float> gFlySpeed(0.0f);
std::atomic<float> gSpinSpeed(5.0f);
std::atomic<float> gGiantSize(2.0f);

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

std::vector<void *> gPlayerList;
void *gLocalPlayer = nullptr;
void *gLocalCharacterController = nullptr;
bool gWasUnderground = false;
float gSavedGroundY = 0.0f;
float gSpinAngle = 0.0f;
JavaVM *gVm = nullptr;

std::atomic<bool> gIl2CppReady(false);
std::atomic<bool> gFunctionsResolved(false);
std::atomic<bool> gInstallerStarted(false);
std::atomic<uint64_t> gPendingHooks(0);
std::atomic<uint64_t> gInstalledHooks(0);
std::mutex gHookMutex;

bool (*isLocalPlayer)(void *) = nullptr;
void (*setObscuredInt)(void *field, int value) = nullptr;
void *(*getMainCamera)() = nullptr;
void *(*getComponentTransform)(void *component) = nullptr;
Vec3 (*getTransformPosition)(void *transform) = nullptr;
void (*setTransformPosition)(void *transform, Vec3 position) = nullptr;
void (*setTransformRotation)(void *transform, Quat rotation) = nullptr;
Vec3 (*getLocalScale)(void *transform) = nullptr;
void (*setLocalScale)(void *transform, Vec3 scale) = nullptr;
Quat (*lookRotation)(Vec3 forward) = nullptr;
Vec3 (*worldToScreenPoint)(void *camera, Vec3 position) = nullptr;
int (*getScreenWidth)() = nullptr;
int (*getScreenHeight)() = nullptr;
void (*glPushMatrix)() = nullptr;
void (*glPopMatrix)() = nullptr;
void (*glLoadPixelMatrix)(float left, float right, float bottom, float top) = nullptr;
void (*glColor)(FeatureColor color) = nullptr;
void (*glBegin)(int mode) = nullptr;
void (*glVertex3)(float x, float y, float z) = nullptr;
void (*glEnd)() = nullptr;
void (*setDetectCollisions)(void *controller, bool value) = nullptr;
void (*createShot)(void *player, Vec3 origin, Vec3 direction, int numWeapon) = nullptr;

void *addrPlayerStart = nullptr;
void *addrPlayerUpdate = nullptr;
void *addrLocalUpdate = nullptr;
void *addrWeaponUpdate = nullptr;
void *addrPlayerLateUpdate = nullptr;
void *addrEnemyLateUpdate = nullptr;
void *addrBotUpdate = nullptr;
void *addrFireOnPostRender = nullptr;
void *addrCCMove = nullptr;
void *addrCCGrounded = nullptr;
void *addrGetPlayerName = nullptr;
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

jstring (*oldGetPlayerName)(void *instance) = nullptr;
void (*oldApplyDamage)(void *instance, void *dm) = nullptr;
void (*oldDie)(void *instance, int idKiller, int myPoints, bool isHeadshot, short weaponType, short damage) = nullptr;
float (*oldGetNewSpeed)(void *instance, float speed) = nullptr;
float (*oldGetDamageMul)(void *instance) = nullptr;
void (*oldPlayerStart)(void *instance) = nullptr;
void (*oldLocalUpdate)(void *instance) = nullptr;
void (*oldPlayerUpdate)(void *instance) = nullptr;
void (*oldPlayerLateUpdate)(void *instance) = nullptr;
void (*oldEnemyLateUpdate)(void *instance) = nullptr;
void (*oldBotUpdate)(void *instance) = nullptr;
void (*oldFireOnPostRender)(void *camera) = nullptr;
void (*oldWeaponUpdate)(void *instance) = nullptr;
int (*oldCCMove)(void *controller, float x, float y, float z) = nullptr;
bool (*oldCCGrounded)(void *controller) = nullptr;

void (*oldInjectionStart)(void *, void *) = nullptr;
void (*oldInjectionDetected)(void *) = nullptr;
void (*oldInjectionAssemblyLoaded)(void *, void *, void *) = nullptr;
bool (*oldInjectionFind)(void *) = nullptr;
bool (*oldAssemblyAllowed)(void *, void *) = nullptr;
int (*oldAssemblyHash)(void *, void *) = nullptr;
void (*oldObscuredStart)(void *, void *) = nullptr;
void (*oldObscuredDetected)(void *) = nullptr;
void (*oldSpeedStart)(void *, void *, float, unsigned char, int) = nullptr;
void (*oldWallStart)(void *, void *, void *) = nullptr;
void (*oldWallInit)(void *) = nullptr;
void (*oldWallDetect)(void *) = nullptr;
void (*oldacmSlow)(void *) = nullptr;
void (*oldacmMy)(void *) = nullptr;
void (*oldacmStatic)() = nullptr;
void (*oldacmPrepare)() = nullptr;
void (*oldBanned)(void *, int) = nullptr;
unsigned int (*oldHash)(void *, int, unsigned int) = nullptr;
void (*oldRpc1)(void *, jstring, void *, void *) = nullptr;
void (*oldRpc2)(void *, jstring, void *, void *) = nullptr;
void *gSkinHookOrigin = nullptr;

void playerStart(void *instance);
void playerUpdate(void *instance);
void localUpdate(void *instance);
void weaponUpdate(void *instance);
void playerLateUpdate(void *instance);
void enemyLateUpdate(void *instance);
void botUpdate(void *instance);
void fireOnPostRender(void *camera);
int ccMove(void *controller, float x, float y, float z);
bool ccGrounded(void *controller);
void applyDamage(void *instance, void *dm);
void die(void *instance, int idKiller, int myPoints, bool isHeadshot, short weaponType, short damage);
float getNewSpeed(void *instance, float speed);
float getDamageMul(void *instance);
jstring getPlayerName(void *instance);
void acInjectionStart(void *t, void *cb);
void acInjectionDetected(void *t);
void acInjectionAssemblyLoaded(void *t, void *s, void *a);
bool acInjectionFind(void *t);
bool acAssemblyAllowed(void *t, void *a);
int acAssemblyHash(void *t, void *a);
void acObscuredStart(void *t, void *cb);
void acObscuredDetected(void *t);
void acSpeedStart(void *t, void *cb, float a, unsigned char b, int c);
void acWallStart(void *t, void *cb, void *pos);
void acWallInit(void *t);
void acWallDetect(void *t);
void acacmSlow(void *t);
void acacmMy(void *t);
void acacmStatic();
void acacmPrepare();
void acBanned(void *t, int reason);
unsigned int acHash(void *buf, int len, unsigned int seed);
bool acSkinTrue(void *instance);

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
    {kHookEnemyLate, &addrEnemyLateUpdate, reinterpret_cast<void *>(enemyLateUpdate), reinterpret_cast<void **>(&oldEnemyLateUpdate)},
    {kHookBot, &addrBotUpdate, reinterpret_cast<void *>(botUpdate), reinterpret_cast<void **>(&oldBotUpdate)},
    {kHookFire, &addrFireOnPostRender, reinterpret_cast<void *>(fireOnPostRender), reinterpret_cast<void **>(&oldFireOnPostRender)},
    {kHookMove, &addrCCMove, reinterpret_cast<void *>(ccMove), reinterpret_cast<void **>(&oldCCMove)},
    {kHookGrounded, &addrCCGrounded, reinterpret_cast<void *>(ccGrounded), reinterpret_cast<void **>(&oldCCGrounded)},
    {kHookDamage, nullptr, reinterpret_cast<void *>(applyDamage), reinterpret_cast<void **>(&oldApplyDamage)},
    {kHookDie, nullptr, reinterpret_cast<void *>(die), reinterpret_cast<void **>(&oldDie)},
    {kHookSpeed, nullptr, reinterpret_cast<void *>(getNewSpeed), reinterpret_cast<void **>(&oldGetNewSpeed)},
    {kHookDamageMul, nullptr, reinterpret_cast<void *>(getDamageMul), reinterpret_cast<void **>(&oldGetDamageMul)},
    {kHookName, &addrGetPlayerName, reinterpret_cast<void *>(getPlayerName), reinterpret_cast<void **>(&oldGetPlayerName)},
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
    {kHookSkin, &addrSkin, reinterpret_cast<void *>(acSkinTrue), reinterpret_cast<void **>(&gSkinHookOrigin)},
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

void resolveFunctions() {
    if (!gIl2CppReady.load() || gFunctionsResolved.load()) {
        return;
    }

    isLocalPlayer = reinterpret_cast<bool (*)(void *)>(resolveGame("PlayerScript", "get_islocal", 0));
    getMainCamera = reinterpret_cast<void *(*)()>(resolveCore("Camera", "get_main", 0));
    getComponentTransform = reinterpret_cast<void *(*)(void *)>(resolveCore("Component", "get_transform", 0));
    getTransformPosition = reinterpret_cast<Vec3 (*)(void *)>(resolveCore("Transform", "get_position", 0));
    setTransformPosition = reinterpret_cast<void (*)(void *, Vec3)>(resolveCore("Transform", "set_position", 1));
    setTransformRotation = reinterpret_cast<void (*)(void *, Quat)>(resolveCore("Transform", "set_rotation", 1));
    getLocalScale = reinterpret_cast<Vec3 (*)(void *)>(resolveCore("Transform", "get_localScale", 0));
    setLocalScale = reinterpret_cast<void (*)(void *, Vec3)>(resolveCore("Transform", "set_localScale", 1));
    lookRotation = reinterpret_cast<Quat (*)(Vec3)>(resolveCore("Quaternion", "LookRotation", 1));
    worldToScreenPoint = reinterpret_cast<Vec3 (*)(void *, Vec3)>(resolveCore("Camera", "WorldToScreenPoint", 1));
    getScreenWidth = reinterpret_cast<int (*)()>(resolveCore("Screen", "get_width", 0));
    getScreenHeight = reinterpret_cast<int (*)()>(resolveCore("Screen", "get_height", 0));
    glPushMatrix = reinterpret_cast<void (*)()>(resolveCore("GL", "PushMatrix", 0));
    glPopMatrix = reinterpret_cast<void (*)()>(resolveCore("GL", "PopMatrix", 0));
    glLoadPixelMatrix = reinterpret_cast<void (*)(float, float, float, float)>(resolveCore("GL", "LoadPixelMatrix", 4));
    glColor = reinterpret_cast<void (*)(FeatureColor)>(resolveCore("GL", "Color", 1));
    glBegin = reinterpret_cast<void (*)(int)>(resolveCore("GL", "Begin", 1));
    glVertex3 = reinterpret_cast<void (*)(float, float, float)>(resolveCore("GL", "Vertex3", 3));
    glEnd = reinterpret_cast<void (*)()>(resolveCore("GL", "End", 0));
    setDetectCollisions = reinterpret_cast<void (*)(void *, bool)>(resolvePhysics("CharacterController", "set_detectCollisions", 1));
    createShot = reinterpret_cast<void (*)(void *, Vec3, Vec3, int)>(resolveGame("PlayerScript", "CreateShot", 3));

    addrPlayerStart = resolveGame("PlayerScript", "Start", 0);
    addrPlayerUpdate = resolveGame("PlayerScript", "Update", 0);
    addrLocalUpdate = resolveGame("PlayerScript", "LocalUpdate", 0);
    addrWeaponUpdate = resolveGame("WeaponScript", "Update", 0);
    addrPlayerLateUpdate = resolveGame("PlayerScript", "LateUpdate", 0);
    addrEnemyLateUpdate = resolveGame("EnemyScript", "LateUpdate", 0);
    addrBotUpdate = resolveGame("BotScript", "Update", 0);
    addrFireOnPostRender = resolveCore("Camera", "FireOnPostRender", 1);
    addrCCMove = resolvePhysics("CharacterController", "Move", 1);
    addrCCGrounded = resolvePhysics("CharacterController", "get_isGrounded", 0);
    addrGetPlayerName = resolveGame("PlayerScript", "get_playerName", 0);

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

    FBLOG("resolve addrs ps=%p pu=%p wu=%p move=%p", addrPlayerStart, addrPlayerUpdate, addrWeaponUpdate, addrCCMove);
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
        tryInstallHooks();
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
    return player != nullptr && isLocalPlayer != nullptr && isLocalPlayer(player);
}

int teamOf(void *player) {
    return player != nullptr ? *reinterpret_cast<int *>(static_cast<char *>(player) + 0x2A8) : 0;
}

void registerPlayer(void *player) {
    if (player == nullptr) {
        return;
    }
    for (void *existing : gPlayerList) {
        if (existing == player) {
            return;
        }
    }
    gPlayerList.push_back(player);
}

bool isEnemy(void *player) {
    if (player == nullptr || player == gLocalPlayer || isLocal(player)) {
        return false;
    }
    if (gLocalPlayer != nullptr && teamOf(player) == teamOf(gLocalPlayer)) {
        return false;
    }
    return true;
}

Vec3 entityPosition(void *entity) {
    if (entity == nullptr || getComponentTransform == nullptr || getTransformPosition == nullptr) {
        return Vec3{0.0f, 0.0f, 0.0f};
    }
    void *transform = getComponentTransform(entity);
    return transform != nullptr ? getTransformPosition(transform) : Vec3{0.0f, 0.0f, 0.0f};
}

void *findClosestEnemy(void *from) {
    void *target = nullptr;
    Vec3 fromPos = entityPosition(from);
    float best = 0.0f;
    for (void *player : gPlayerList) {
        if (!isEnemy(player)) {
            continue;
        }
        Vec3 pos = entityPosition(player);
        float dx = pos.x - fromPos.x;
        float dy = pos.y - fromPos.y;
        float dz = pos.z - fromPos.z;
        float distance = dx * dx + dy * dy + dz * dz;
        if (target == nullptr || distance < best) {
            target = player;
            best = distance;
        }
    }
    return target;
}

Quat makeSpinQuat(float degrees) {
    float radians = degrees * 0.01745329252f;
    float half = radians * 0.5f;
    return Quat{0.0f, sinf(half), 0.0f, cosf(half)};
}

void applySpinAndGiant(void *entity, void *psOverride) {
    if (!gSpinBot.load() && !gGiantEnemy.load()) {
        return;
    }
    if (entity == nullptr) {
        return;
    }
    void *ps = psOverride != nullptr ? psOverride : entity;
    if (psOverride == nullptr && isLocal(entity)) {
        return;
    }
    int myTeam = gLocalPlayer != nullptr ? teamOf(gLocalPlayer) : 0;
    if (ps != nullptr && teamOf(ps) == myTeam) {
        return;
    }
    void *transform = getComponentTransform != nullptr ? getComponentTransform(entity) : nullptr;
    if (transform == nullptr) {
        return;
    }
    if (gSpinBot.load() && setTransformRotation != nullptr) {
        gSpinAngle += gSpinSpeed.load() * 0.016f;
        if (gSpinAngle >= 360.0f) {
            gSpinAngle -= 360.0f;
        }
        setTransformRotation(transform, makeSpinQuat(gSpinAngle));
    }
    if (gGiantEnemy.load() && getLocalScale != nullptr && setLocalScale != nullptr) {
        Vec3 scale = getLocalScale(transform);
        float size = gGiantSize.load();
        scale.x = size;
        scale.y = size;
        scale.z = size;
        setLocalScale(transform, scale);
    }
}

void applyUnderground() {
    if (gLocalPlayer == nullptr || getComponentTransform == nullptr || getTransformPosition == nullptr ||
        setTransformPosition == nullptr) {
        return;
    }
    void *transform = getComponentTransform(gLocalPlayer);
    if (transform == nullptr) {
        return;
    }
    Vec3 position = getTransformPosition(transform);
    if (gUnderground.load()) {
        if (!gWasUnderground) {
            gSavedGroundY = position.y;
            gWasUnderground = true;
        }
        if (gLocalCharacterController != nullptr && setDetectCollisions != nullptr) {
            setDetectCollisions(gLocalCharacterController, false);
        }
        position.y = -30.0f;
        setTransformPosition(transform, position);
    } else if (gWasUnderground) {
        if (gLocalCharacterController != nullptr && setDetectCollisions != nullptr) {
            setDetectCollisions(gLocalCharacterController, true);
        }
        position.y = gSavedGroundY;
        setTransformPosition(transform, position);
        gWasUnderground = false;
    }
}

void shootAt(void *player, void *target) {
    if (player == nullptr || target == nullptr || createShot == nullptr) {
        return;
    }
    Vec3 origin = entityPosition(player);
    Vec3 targetPos = entityPosition(target);
    origin.y += 1.6f;
    targetPos.y += 1.7f;
    Vec3 direction{targetPos.x - origin.x, targetPos.y - origin.y, targetPos.z - origin.z};
    float length = sqrtf(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
    if (length <= 0.001f) {
        return;
    }
    direction.x /= length;
    direction.y /= length;
    direction.z /= length;
    createShot(player, origin, direction, 0);
}

jstring getPlayerName(void *instance) {
    if (gKillfeedSpoofer.load() && gVm != nullptr) {
        JNIEnv *env = nullptr;
        if (gVm->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6) == JNI_OK && env != nullptr) {
            return env->NewStringUTF("Player");
        }
    }
    return oldGetPlayerName != nullptr ? oldGetPlayerName(instance) : nullptr;
}

void applyDamage(void *instance, void *dm) {
    if (gNoDeath.load() && isLocal(instance)) {
        return;
    }
    if (oldApplyDamage != nullptr) {
        oldApplyDamage(instance, dm);
    }
}

void die(void *instance, int idKiller, int myPoints, bool isHeadshot, short weaponType, short damage) {
    if (gNoDeath.load() && isLocal(instance)) {
        return;
    }
    if (oldDie != nullptr) {
        oldDie(instance, idKiller, myPoints, isHeadshot, weaponType, damage);
    }
}

float getNewSpeed(void *instance, float speed) {
    float result = oldGetNewSpeed != nullptr ? oldGetNewSpeed(instance, speed) : speed;
    if (isLocal(instance)) {
        float multiplier = gSpeedMultiplier.load();
        if (multiplier > 0.0f) {
            result *= multiplier;
        }
    }
    return result;
}

float getDamageMul(void *instance) {
    float result = oldGetDamageMul != nullptr ? oldGetDamageMul(instance) : 1.0f;
    if (isLocal(instance)) {
        float multiplier = gDamageMultiplier.load();
        if (multiplier > 0.0f) {
            result *= multiplier;
        }
    }
    return result;
}

void playerStart(void *instance) {
    if (oldPlayerStart != nullptr) {
        oldPlayerStart(instance);
    }
    registerPlayer(instance);
}

void localUpdate(void *instance) {
    if (oldLocalUpdate != nullptr) {
        oldLocalUpdate(instance);
    }
    if (instance == nullptr) {
        return;
    }
    gLocalPlayer = instance;
    gLocalCharacterController = *reinterpret_cast<void **>(static_cast<char *>(instance) + 0xE0);
    registerPlayer(instance);
    if (gNoFallDamage.load()) {
        *reinterpret_cast<float *>(static_cast<char *>(instance) + 0xB8) = 0.0f;
        *reinterpret_cast<float *>(static_cast<char *>(instance) + 0xBC) = 0.0f;
    }
    if (gNoSpread.load()) {
        *reinterpret_cast<float *>(static_cast<char *>(instance) + 0x4D8) = 0.0f;
    }
    if (gAutoRespawn.load() && *reinterpret_cast<bool *>(static_cast<char *>(instance) + 0x54)) {
        *reinterpret_cast<float *>(static_cast<char *>(instance) + 0x5F8) = 0.0f;
    }
    if (gTeleKill.load() || gAutoFireAim.load() || gTeleportPlayer.load()) {
        void *target = findClosestEnemy(instance);
        if (target != nullptr) {
            if (gTeleKill.load() || gTeleportPlayer.load()) {
                void *transform = getComponentTransform != nullptr ? getComponentTransform(instance) : nullptr;
                void *targetTransform = getComponentTransform != nullptr ? getComponentTransform(target) : nullptr;
                if (transform != nullptr && targetTransform != nullptr && setTransformPosition != nullptr) {
                    setTransformPosition(transform, getTransformPosition(targetTransform));
                }
            }
            if (!gTeleportPlayer.load() || gTeleKill.load()) {
                shootAt(instance, target);
            }
        }
    }
}

void playerUpdate(void *instance) {
    if (oldPlayerUpdate != nullptr) {
        oldPlayerUpdate(instance);
    }
    if (instance == nullptr) {
        return;
    }
    registerPlayer(instance);
    applyUnderground();
    if (!gAimbot.load() || gLocalPlayer == nullptr || instance != gLocalPlayer ||
        getMainCamera == nullptr || getComponentTransform == nullptr ||
        getTransformPosition == nullptr || setTransformRotation == nullptr || lookRotation == nullptr) {
        return;
    }
    void *camera = getMainCamera();
    if (camera == nullptr) {
        return;
    }
    void *cameraTransform = getComponentTransform(camera);
    if (cameraTransform == nullptr) {
        return;
    }
    Vec3 cameraPosition = getTransformPosition(cameraTransform);
    void *target = findClosestEnemy(instance);
    if (target == nullptr) {
        return;
    }
    Vec3 targetPosition = entityPosition(target);
    Vec3 direction{targetPosition.x - cameraPosition.x,
                   targetPosition.y + 1.7f - cameraPosition.y,
                   targetPosition.z - cameraPosition.z};
    float length = sqrtf(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
    if (length <= 0.001f) {
        return;
    }
    direction.x /= length;
    direction.y /= length;
    direction.z /= length;
    setTransformRotation(cameraTransform, lookRotation(direction));
}

void playerLateUpdate(void *instance) {
    if (oldPlayerLateUpdate != nullptr) {
        oldPlayerLateUpdate(instance);
    }
    applySpinAndGiant(instance, nullptr);
}

void enemyLateUpdate(void *instance) {
    if (oldEnemyLateUpdate != nullptr) {
        oldEnemyLateUpdate(instance);
    }
    applySpinAndGiant(instance, nullptr);
}

void botUpdate(void *instance) {
    if (oldBotUpdate != nullptr) {
        oldBotUpdate(instance);
    }
    void *ps = instance != nullptr ? *reinterpret_cast<void **>(static_cast<char *>(instance) + 0x28) : nullptr;
    applySpinAndGiant(instance, ps);
}

void fireOnPostRender(void *camera) {
    if (oldFireOnPostRender != nullptr) {
        oldFireOnPostRender(camera);
    }
    if (!gEsp.load() || camera == nullptr || getMainCamera == nullptr || camera != getMainCamera() ||
        worldToScreenPoint == nullptr || glPushMatrix == nullptr || glPopMatrix == nullptr ||
        glLoadPixelMatrix == nullptr || glColor == nullptr || glBegin == nullptr ||
        glVertex3 == nullptr || glEnd == nullptr) {
        return;
    }
    int width = getScreenWidth != nullptr ? getScreenWidth() : 0;
    int height = getScreenHeight != nullptr ? getScreenHeight() : 0;
    if (width <= 0 || height <= 0) {
        return;
    }
    glPushMatrix();
    glLoadPixelMatrix(0.0f, static_cast<float>(width), 0.0f, static_cast<float>(height));
    glColor(FeatureColor{0.0f, 1.0f, 1.0f, 1.0f});
    glBegin(1);
    for (void *player : gPlayerList) {
        if (!isEnemy(player)) {
            continue;
        }
        Vec3 position = entityPosition(player);
        Vec3 feet = worldToScreenPoint(camera, position);
        Vec3 head = worldToScreenPoint(camera, Vec3{position.x, position.y + 1.7f, position.z});
        if (feet.z <= 0.0f || head.z <= 0.0f) {
            continue;
        }
        float halfWidth = (head.y - feet.y) * 0.18f;
        if (halfWidth < 4.0f) {
            halfWidth = 4.0f;
        }
        glVertex3(feet.x - halfWidth, feet.y, 0.0f);
        glVertex3(feet.x - halfWidth, head.y, 0.0f);
        glVertex3(feet.x + halfWidth, feet.y, 0.0f);
        glVertex3(feet.x + halfWidth, head.y, 0.0f);
        glVertex3(feet.x - halfWidth, head.y, 0.0f);
        glVertex3(feet.x + halfWidth, feet.y, 0.0f);
    }
    glEnd();
    glPopMatrix();
}

void weaponUpdate(void *instance) {
    if (oldWeaponUpdate != nullptr) {
        oldWeaponUpdate(instance);
    }
    if (instance == nullptr || !*reinterpret_cast<bool *>(static_cast<char *>(instance) + 0x398)) {
        return;
    }
    char *weapon = static_cast<char *>(instance);
    if (gInfiniteAmmo.load() && setObscuredInt != nullptr) {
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
    if (gRapidFire.load() || gTeleKill.load()) {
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
    if (multiplier > 0.0f) {
        *reinterpret_cast<short *>(weapon + 0x32A) =
                static_cast<short>(*reinterpret_cast<short *>(weapon + 0x328) * multiplier);
    }
}

int ccMove(void *controller, float x, float y, float z) {
    if (controller != nullptr && controller == gLocalCharacterController) {
        float multiplier = gSpeedMultiplier.load();
        if (multiplier > 0.0f) {
            x *= multiplier;
            z *= multiplier;
        }
        if (gSuperJump.load() && y > 0.0f) {
            y *= 2.5f;
        }
        if (gFlyHack.load()) {
            y = gFlySpeed.load();
        }
        if (gClimbJumping.load() && gLocalPlayer != nullptr &&
            *reinterpret_cast<bool *>(static_cast<char *>(gLocalPlayer) + 0x3B0)) {
            y = 0.35f;
        }
    }
    return oldCCMove != nullptr ? oldCCMove(controller, x, y, z) : 0;
}

bool ccGrounded(void *controller) {
    if (gFlyHack.load() && controller == gLocalCharacterController) {
        return false;
    }
    return oldCCGrounded != nullptr ? oldCCGrounded(controller) : false;
}

void acInjectionStart(void *t, void *cb) {
    if (gAntiCheatBypass.load()) {
        return;
    }
    if (oldInjectionStart != nullptr) {
        oldInjectionStart(t, cb);
    }
}

void acInjectionDetected(void *t) {
    if (gAntiCheatBypass.load()) {
        return;
    }
    if (oldInjectionDetected != nullptr) {
        oldInjectionDetected(t);
    }
}

void acInjectionAssemblyLoaded(void *t, void *s, void *a) {
    if (gAntiCheatBypass.load()) {
        return;
    }
    if (oldInjectionAssemblyLoaded != nullptr) {
        oldInjectionAssemblyLoaded(t, s, a);
    }
}

bool acInjectionFind(void *t) {
    if (gAntiCheatBypass.load()) {
        return false;
    }
    return oldInjectionFind != nullptr ? oldInjectionFind(t) : false;
}

bool acAssemblyAllowed(void *t, void *a) {
    if (gAntiCheatBypass.load()) {
        return true;
    }
    return oldAssemblyAllowed != nullptr ? oldAssemblyAllowed(t, a) : true;
}

int acAssemblyHash(void *t, void *a) {
    if (gAntiCheatBypass.load()) {
        return 0;
    }
    return oldAssemblyHash != nullptr ? oldAssemblyHash(t, a) : 0;
}

void acObscuredStart(void *t, void *cb) {
    if (gAntiCheatBypass.load()) {
        return;
    }
    if (oldObscuredStart != nullptr) {
        oldObscuredStart(t, cb);
    }
}

void acObscuredDetected(void *t) {
    if (gAntiCheatBypass.load()) {
        return;
    }
    if (oldObscuredDetected != nullptr) {
        oldObscuredDetected(t);
    }
}

void acSpeedStart(void *t, void *cb, float a, unsigned char b, int c) {
    if (gAntiCheatBypass.load()) {
        return;
    }
    if (oldSpeedStart != nullptr) {
        oldSpeedStart(t, cb, a, b, c);
    }
}

void acWallStart(void *t, void *cb, void *pos) {
    if (gAntiCheatBypass.load()) {
        return;
    }
    if (oldWallStart != nullptr) {
        oldWallStart(t, cb, pos);
    }
}

void acWallInit(void *t) {
    if (gAntiCheatBypass.load()) {
        return;
    }
    if (oldWallInit != nullptr) {
        oldWallInit(t);
    }
}

void acWallDetect(void *t) {
    if (gAntiCheatBypass.load()) {
        return;
    }
    if (oldWallDetect != nullptr) {
        oldWallDetect(t);
    }
}

void acacmSlow(void *t) {
    if (gAntiCheatBypass.load()) {
        return;
    }
    if (oldacmSlow != nullptr) {
        oldacmSlow(t);
    }
}

void acacmMy(void *t) {
    if (gAntiCheatBypass.load()) {
        return;
    }
    if (oldacmMy != nullptr) {
        oldacmMy(t);
    }
}

void acacmStatic() {
    if (gAntiCheatBypass.load()) {
        return;
    }
    if (oldacmStatic != nullptr) {
        oldacmStatic();
    }
}

void acacmPrepare() {
    if (gAntiCheatBypass.load()) {
        return;
    }
    if (oldacmPrepare != nullptr) {
        oldacmPrepare();
    }
}

void acBanned(void *t, int reason) {
    if (gAntiCheatBypass.load()) {
        return;
    }
    if (oldBanned != nullptr) {
        oldBanned(t, reason);
    }
}

unsigned int acHash(void *buf, int len, unsigned int seed) {
    if (gAntiCheatBypass.load()) {
        return 0;
    }
    return oldHash != nullptr ? oldHash(buf, len, seed) : 0;
}

bool acSkinTrue(void *) {
    return true;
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
            if (enabled) requestHooks(kHookFire | kHookPlayerStart);
            break;
        case FeatureAimbot:
            gAimbot.store(enabled);
            if (enabled) requestHooks(kHookPlayerUpdate | kHookPlayerStart);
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
            gFlySpeed.store(value / 10.0f);
            if (value > 0) requestHooks(kHookMove);
            break;
        case FeatureSpinBot:
            gSpinBot.store(enabled);
            if (enabled) requestHooks(kHookPlayerLate | kHookEnemyLate | kHookBot | kHookPlayerStart);
            break;
        case FeatureSpinSpeed:
            gSpinSpeed.store(value > 0 ? value / 10.0f : 5.0f);
            break;
        case FeatureGiantEnemy:
            gGiantEnemy.store(enabled);
            if (enabled) requestHooks(kHookPlayerLate | kHookEnemyLate | kHookBot | kHookPlayerStart);
            break;
        case FeatureGiantSize:
            gGiantSize.store(value > 0 ? value / 10.0f : 2.0f);
            break;
        case FeatureAntiCheatBypass:
            gAntiCheatBypass.store(enabled);
            if (enabled) requestHooks(kHookAntiCheat);
            break;
        case FeatureUnlockedSkins:
            gUnlockedSkins.store(enabled);
            if (enabled) requestHooks(kHookSkin);
            break;
        case FeatureTeleKill:
            gTeleKill.store(enabled);
            if (enabled) requestHooks(kHookLocalUpdate | kHookPlayerStart | kHookWeaponUpdate);
            break;
        case FeatureUnderground:
            gUnderground.store(enabled);
            if (enabled) requestHooks(kHookPlayerUpdate);
            break;
        case FeatureAutoFireAim:
            gAutoFireAim.store(enabled);
            if (enabled) requestHooks(kHookLocalUpdate | kHookPlayerStart);
            break;
        case FeatureKillfeedSpoofer:
            gKillfeedSpoofer.store(enabled);
            if (enabled) requestHooks(kHookName);
            break;
        case FeatureTeleportPlayer:
            gTeleportPlayer.store(enabled);
            if (enabled) requestHooks(kHookLocalUpdate | kHookPlayerStart);
            break;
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
        case FeatureSpinBot: return gSpinBot.load();
        case FeatureGiantEnemy: return gGiantEnemy.load();
        case FeatureAntiCheatBypass: return gAntiCheatBypass.load();
        case FeatureUnlockedSkins: return gUnlockedSkins.load();
        case FeatureTeleKill: return gTeleKill.load();
        case FeatureUnderground: return gUnderground.load();
        case FeatureAutoFireAim: return gAutoFireAim.load();
        case FeatureKillfeedSpoofer: return gKillfeedSpoofer.load();
        case FeatureTeleportPlayer: return gTeleportPlayer.load();
        default: return false;
    }
}

}  // namespace injectarmplus
