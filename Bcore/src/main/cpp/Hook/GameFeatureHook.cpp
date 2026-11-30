#include "GameFeatureHook.h"

#include "../Dobby/dobby.h"
#include "../Log.h"

#include <atomic>
#include <cinttypes>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits.h>
#include <mutex>
#include <pthread.h>
#include <string>
#include <unistd.h>
#include <vector>

namespace {

const char *kLibrary = "libil2cpp.so";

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
const uint64_t kHookAntiCheat = 1ULL << 15;
const uint64_t kHookSkin = 1ULL << 16;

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

std::atomic<uintptr_t> gBase(0);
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
void (*getLocalScale)(void *transform, Vec3 *out) = nullptr;
void (*setLocalScale)(void *transform, Vec3 *scale) = nullptr;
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

uintptr_t findLibrary(const char *library) {
    char line[1024];
    FILE *maps = fopen("/proc/self/maps", "r");
    if (maps == nullptr) {
        return 0;
    }
    uintptr_t address = 0;
    while (fgets(line, sizeof(line), maps) != nullptr) {
        uintptr_t start = 0;
        uintptr_t end = 0;
        char flags[8] = {0};
        char path[PATH_MAX] = {0};
        if (sscanf(line, "%" SCNxPTR "-%" SCNxPTR " %7s %*x %*x:%*x %*u %s",
                   &start, &end, flags, path) != 4) {
            continue;
        }
        if (strstr(flags, "r-xp") == nullptr || strstr(path, library) == nullptr) {
            continue;
        }
        address = start;
        break;
    }
    fclose(maps);
    return address;
}

void resolveFunctions() {
    if (gFunctionsResolved.load()) {
        return;
    }
    uintptr_t base = gBase.load();
    if (base == 0) {
        base = findLibrary(kLibrary);
        gBase.store(base);
    }
    if (base == 0) {
        return;
    }

#if defined(__aarch64__)
    isLocalPlayer = reinterpret_cast<bool (*)(void *)>(base + 0x1867ECC);
    setObscuredInt = reinterpret_cast<void (*)(void *, int)>(base + 0x1971BB0);
    getMainCamera = reinterpret_cast<void *(*)()>(base + 0x2F278F8);
    getComponentTransform = reinterpret_cast<void *(*)(void *)>(base + 0x2F5029C);
    getTransformPosition = reinterpret_cast<Vec3 (*)(void *)>(base + 0x2F5C76C);
    setTransformPosition = reinterpret_cast<void (*)(void *, Vec3)>(base + 0x2F5C80C);
    setTransformRotation = reinterpret_cast<void (*)(void *, Quat)>(base + 0x2F5CA94);
    getLocalScale = reinterpret_cast<void (*)(void *, Vec3 *)>(base + 0x2F5CED4);
    setLocalScale = reinterpret_cast<void (*)(void *, Vec3 *)>(base + 0x2F5CF6C);
    lookRotation = reinterpret_cast<Quat (*)(Vec3)>(base + 0x2F49160);
    worldToScreenPoint = reinterpret_cast<Vec3 (*)(void *, Vec3)>(base + 0x2F273E0);
    getScreenWidth = reinterpret_cast<int (*)()>(base + 0x2F305FC);
    getScreenHeight = reinterpret_cast<int (*)()>(base + 0x2F30624);
    glPushMatrix = reinterpret_cast<void (*)()>(base + 0x2F32468);
    glPopMatrix = reinterpret_cast<void (*)()>(base + 0x2F32490);
    glLoadPixelMatrix = reinterpret_cast<void (*)(float, float, float, float)>(base + 0x2F326A8);
    glColor = reinterpret_cast<void (*)(FeatureColor)>(base + 0x2F322AC);
    glBegin = reinterpret_cast<void (*)(int)>(base + 0x2F32700);
    glVertex3 = reinterpret_cast<void (*)(float, float, float)>(base + 0x2F320B4);
    glEnd = reinterpret_cast<void (*)()>(base + 0x2F3273C);
    setDetectCollisions = reinterpret_cast<void (*)(void *, bool)>(base + 0x2F9F8AC);
    createShot = reinterpret_cast<void (*)(void *, Vec3, Vec3, int)>(base + 0x187CB9C);
#endif
    gFunctionsResolved.store(true);
}

bool hookAt(uintptr_t offset, void *replacement, void **original) {
    uintptr_t base = gBase.load();
    if (base == 0) {
        return false;
    }
    return DobbyHook(reinterpret_cast<void *>(base + offset), replacement, original) == 0;
}

void tryInstallHooks() {
    if (gBase.load() == 0) {
        return;
    }
    resolveFunctions();

    std::lock_guard<std::mutex> lock(gHookMutex);
    uint64_t pending = gPendingHooks.load();
    uint64_t installed = gInstalledHooks.load();
    uint64_t wanted = pending & ~installed;
    if (wanted == 0) {
        return;
    }

#if defined(__aarch64__)
    if ((wanted & kHookPlayerStart) && hookAt(0x186A590, reinterpret_cast<void *>(PlayerStart), reinterpret_cast<void **>(&oldPlayerStart))) {
        installed |= kHookPlayerStart;
    }
    if ((wanted & kHookPlayerUpdate) && hookAt(0x187E32C, reinterpret_cast<void *>(PlayerUpdate), reinterpret_cast<void **>(&oldPlayerUpdate))) {
        installed |= kHookPlayerUpdate;
    }
    if ((wanted & kHookLocalUpdate) && hookAt(0x18741DC, reinterpret_cast<void *>(LocalUpdate), reinterpret_cast<void **>(&oldLocalUpdate))) {
        installed |= kHookLocalUpdate;
    }
    if ((wanted & kHookWeaponUpdate) && hookAt(0x18D7854, reinterpret_cast<void *>(WeaponUpdate), reinterpret_cast<void **>(&oldWeaponUpdate))) {
        installed |= kHookWeaponUpdate;
    }
    if ((wanted & kHookPlayerLate) && hookAt(0x187FC48, reinterpret_cast<void *>(PlayerLateUpdate), reinterpret_cast<void **>(&oldPlayerLateUpdate))) {
        installed |= kHookPlayerLate;
    }
    if ((wanted & kHookEnemyLate) && hookAt(0x1820940, reinterpret_cast<void *>(EnemyLateUpdate), reinterpret_cast<void **>(&oldEnemyLateUpdate))) {
        installed |= kHookEnemyLate;
    }
    if ((wanted & kHookBot) && hookAt(0x1898A6C, reinterpret_cast<void *>(BotUpdate), reinterpret_cast<void **>(&oldBotUpdate))) {
        installed |= kHookBot;
    }
    if ((wanted & kHookFire) && hookAt(0x2F27FA4, reinterpret_cast<void *>(FireOnPostRender), reinterpret_cast<void **>(&oldFireOnPostRender))) {
        installed |= kHookFire;
    }
    if ((wanted & kHookMove) && hookAt(0x2F9F43C, reinterpret_cast<void *>(CCMove), reinterpret_cast<void **>(&oldCCMove))) {
        installed |= kHookMove;
    }
    if ((wanted & kHookGrounded) && hookAt(0x2F9F574, reinterpret_cast<void *>(CCGrounded), reinterpret_cast<void **>(&oldCCGrounded))) {
        installed |= kHookGrounded;
    }
    if ((wanted & kHookDamage) && hookAt(0x187A4EC, reinterpret_cast<void *>(ApplyDamage), reinterpret_cast<void **>(&oldApplyDamage))) {
        installed |= kHookDamage;
    }
    if ((wanted & kHookDie) && hookAt(0x188B3B4, reinterpret_cast<void *>(Die), reinterpret_cast<void **>(&oldDie))) {
        installed |= kHookDie;
    }
    if ((wanted & kHookSpeed) && hookAt(0x1868304, reinterpret_cast<void *>(GetNewSpeed), reinterpret_cast<void **>(&oldGetNewSpeed))) {
        installed |= kHookSpeed;
    }
    if ((wanted & kHookDamageMul) && hookAt(0x187390C, reinterpret_cast<void *>(GetDamageMul), reinterpret_cast<void **>(&oldGetDamageMul))) {
        installed |= kHookDamageMul;
    }
    if ((wanted & kHookName) && hookAt(0x1868F80, reinterpret_cast<void *>(GetPlayerName), reinterpret_cast<void **>(&oldGetPlayerName))) {
        installed |= kHookName;
    }
    if (wanted & kHookAntiCheat) {
        bool ok = true;
        ok = hookAt(0x19C676C, reinterpret_cast<void *>(acInjectionStart), reinterpret_cast<void **>(&oldInjectionStart)) && ok;
        ok = hookAt(0x19C7070, reinterpret_cast<void *>(acInjectionDetected), reinterpret_cast<void **>(&oldInjectionDetected)) && ok;
        ok = hookAt(0x19C746C, reinterpret_cast<void *>(acInjectionAssemblyLoaded), reinterpret_cast<void **>(&oldInjectionAssemblyLoaded)) && ok;
        ok = hookAt(0x19C70B4, reinterpret_cast<void *>(acInjectionFind), reinterpret_cast<void **>(&oldInjectionFind)) && ok;
        ok = hookAt(0x19C749C, reinterpret_cast<void *>(acAssemblyAllowed), reinterpret_cast<void **>(&oldAssemblyAllowed)) && ok;
        ok = hookAt(0x19C79E4, reinterpret_cast<void *>(acObscuredStart), reinterpret_cast<void **>(&oldObscuredStart)) && ok;
        ok = hookAt(0x19C7F1C, reinterpret_cast<void *>(acObscuredDetected), reinterpret_cast<void **>(&oldObscuredDetected)) && ok;
        ok = hookAt(0x19C82C8, reinterpret_cast<void *>(acSpeedStart), reinterpret_cast<void **>(&oldSpeedStart)) && ok;
        ok = hookAt(0x19C8FA0, reinterpret_cast<void *>(acWallStart), reinterpret_cast<void **>(&oldWallStart)) && ok;
        ok = hookAt(0x19C935C, reinterpret_cast<void *>(acWallInit), reinterpret_cast<void **>(&oldWallInit)) && ok;
        ok = hookAt(0x19C9DFC, reinterpret_cast<void *>(acWallDetect), reinterpret_cast<void **>(&oldWallDetect)) && ok;
        ok = hookAt(0x17733C4, reinterpret_cast<void *>(acacmSlow), reinterpret_cast<void **>(&oldacmSlow)) && ok;
        ok = hookAt(0x1773624, reinterpret_cast<void *>(acacmMy), reinterpret_cast<void **>(&oldacmMy)) && ok;
        ok = hookAt(0x1773B4C, reinterpret_cast<void *>(acacmStatic), reinterpret_cast<void **>(&oldacmStatic)) && ok;
        ok = hookAt(0x1773A94, reinterpret_cast<void *>(acacmPrepare), reinterpret_cast<void **>(&oldacmPrepare)) && ok;
        ok = hookAt(0x185FF24, reinterpret_cast<void *>(acBanned), reinterpret_cast<void **>(&oldBanned)) && ok;
        (void)ok;
        installed |= kHookAntiCheat;
    }
    if ((wanted & kHookSkin) && hookAt(0x17C7888, reinterpret_cast<void *>(acSkinTrue), reinterpret_cast<void **>(&gSkinHookOrigin))) {
        installed |= kHookSkin;
    }
#else
    (void)wanted;
#endif
    gInstalledHooks.store(installed);
}

void requestHooks(uint64_t hooks) {
    gPendingHooks.fetch_or(hooks);
    tryInstallHooks();
}

void *gameHookThread(void *) {
    for (int attempt = 0; attempt < 300; ++attempt) {
        if (gBase.load() == 0) {
            gBase.store(findLibrary(kLibrary));
        }
        if (gBase.load() != 0) {
            resolveFunctions();
            tryInstallHooks();
            return nullptr;
        }
        sleep(1);
    }
    return nullptr;
}

void onImageLoaded(const char *imageName, void *) {
    if (imageName == nullptr || strstr(imageName, kLibrary) == nullptr) {
        return;
    }
    gBase.store(findLibrary(kLibrary));
    resolveFunctions();
    tryInstallHooks();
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
        Vec3 scale{0.0f, 0.0f, 0.0f};
        getLocalScale(transform, &scale);
        float size = gGiantSize.load();
        scale.x = size;
        scale.y = size;
        scale.z = size;
        setLocalScale(transform, &scale);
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
    dobby_register_image_load_callback(onImageLoaded);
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
