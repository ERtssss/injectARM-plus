#include "KuboomReference.h"

#include "HookRegistry.h"

#include "../Dobby/dobby.h"
#include "../Log.h"
#include "../SDK/Unity/Il2Cpp.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <pthread.h>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <unistd.h>
#include <vector>

namespace injectarmplus {
namespace kuboomref {
namespace {

const char *kGameImage = "Assembly-CSharp.dll";
const char *kCoreImage = "UnityEngine.CoreModule.dll";
const char *kLegacyCoreImage = "UnityEngine.dll";
const char *kPhysicsImage = "UnityEngine.PhysicsModule.dll";
const char *kAcImage = "CodeStage.AntiCheat.ObscuredTypes";
const char *kDetectorNamespace = "CodeStage.AntiCheat.Detectors";
const char *kPhotonNamespace = "ExitGames.Client.Photon";

enum Feature {
    FEAT_ANTIBAN = 1,
    FEAT_BARKDOG_BYPASS = 2,
    FEAT_LUA_MONITOR = 3,
    FEAT_ANTIKICK = 4,
    FEAT_AIMBOT = 5,
    FEAT_AIM_FOV = 6,
    FEAT_AUTOFIRE = 7,
    FEAT_SILENT_AIM = 8,
    FEAT_SILENT_FOV = 9,
    FEAT_WALLBANG = 10,
    FEAT_NO_RECOIL = 11,
    FEAT_NO_SPREAD = 12,
    FEAT_NO_SHAKE = 13,
    FEAT_FIRE_RATE = 14,
    FEAT_DAMAGE_MULT = 15,
    FEAT_FAST_RELOAD = 16,
    FEAT_INF_AMMO = 17,
    FEAT_SHOTGUN_PELLETS = 18,
    FEAT_BURST_SHOTS = 19,
    FEAT_ALWAYS_SHOOT = 20,
    FEAT_GRENADE_MOD = 21,
    FEAT_GODMODE = 22,
    FEAT_ANTI_FLASH = 23,
    FEAT_ANTI_FREEZE_SLOW = 24,
    FEAT_NO_FALL = 25,
    FEAT_SPEED_MULT = 26,
    FEAT_JUMP_MULT = 27,
    FEAT_ALL_PERKS = 28,
    FEAT_INF_STAMINA = 29,
    FEAT_AIR_JUMP = 30,
    FEAT_TELEPORT_UP = 31,
    FEAT_INSTANT_BOMB = 32,
    FEAT_ESP_BOX = 33,
    FEAT_ESP_LINE = 34,
    FEAT_ESP_HEALTH = 35,
    FEAT_WALL_NAMES = 36,
    FEAT_RADAR_ALL = 37,
    FEAT_REVEAL_HIDDEN = 38,
    FEAT_NO_FOG = 39,
    FEAT_FOV_VAL = 40,
    FEAT_THIRD_PERSON = 41,
    FEAT_PVE_PACIFY = 42,
    FEAT_PVE_ONEHIT = 43,
    FEAT_LAB_SAFE_LIMIT = 44,
    FEAT_NO_ADS = 45,
    FEAT_INSTANT_REWARDED = 46,
    FEAT_UNLOCK_ALL = 47,
    FEAT_FREE_BOMB_SHOP = 48,
    FEAT_LOCAL_VIP = 49,
    FEAT_DEV_CONSOLE = 50,
    FEAT_EXEC_CMD_BTN = 51,
    FEAT_EXEC_LUA_BTN = 52,
    FEAT_DEV_INPUT_TEXT = 53,
    FEAT_FAKE_LAG = 54,
    FEAT_FAKE_LAG_MS = 55,
    FEAT_CLAIM_MASTER = 56,
    FEAT_RESTART_ROUND = 57,
    FEAT_ADD_SCORE = 58,
    FEAT_SPAWN_MONSTER = 59,
    FEAT_RETRY = 60,
    FEAT_ESP_BOX3D = 61,
    FEAT_ESP_LINE_POS = 62,
    FEAT_ESP_NAME = 63,
    FEAT_ESP_DISTANCE = 64,
    FEAT_ESP_SKELETON = 65,
    FEAT_ESP_LOOK_DIR = 66,
    FEAT_ESP_TRAIL = 67,
    FEAT_ESP_BULLET_TRACE = 68,
    FEAT_ESP_OFF_X = 69,
    FEAT_ESP_OFF_Y = 70,
    FEAT_COUNT = 71,
};

struct Vec3 {
    float x;
    float y;
    float z;
};

struct Ray {
    Vec3 m_Origin;
    Vec3 m_Direction;
};

struct ObscuredFloatVal {
    int32_t currentCryptoKey;
    int32_t pad0;
    void *hiddenValue;
    float fakeValue;
    uint8_t inited;
    uint8_t pad1[3];
};

struct MethodRef {
    void *ptr = nullptr;
    const MethodInfo *info = nullptr;

    bool valid() const {
        return ptr != nullptr;
    }
};

struct EnemyTrack {
    Vec3 pos{};
    Vec3 previous{};
    double time = 0.0;
    bool valid = false;
};

struct BulletTracer {
    Vec3 start;
    Vec3 end;
    double time;
};

std::atomic<bool> gStateBool[FEAT_COUNT]{};
std::atomic<int> gStateInt[FEAT_COUNT]{};
std::atomic<float> gStateFloat[FEAT_COUNT]{};
std::atomic<bool> gReady(false);
std::atomic<bool> gStarted(false);
std::atomic<bool> gInstalled(false);
std::atomic<bool> gReqTeleportUp(false);
std::atomic<bool> gReqExecCmd(false);
std::atomic<bool> gReqExecLua(false);
std::atomic<bool> gReqClaimMaster(false);
std::atomic<bool> gReqRestartRound(false);
std::atomic<bool> gReqAddScore(false);
std::atomic<bool> gReqSpawnMonster(false);
std::atomic<bool> gReqRetry(false);
std::atomic<double> gLastTick(0.0);
std::mutex gTextMutex;
std::string gText;
std::mutex gEspMutex;
std::vector<std::string> gEspLines;
std::mutex gTrackMutex;
std::unordered_map<uintptr_t, EnemyTrack> gEnemyTracks;
std::vector<BulletTracer> gBulletTracers;
std::unordered_set<void *> gHooked;

MethodRef mKubeBan;
MethodRef mOHBanned;
MethodRef mGPSBanPlayer;
MethodRef mGPSDetectCopy;
MethodRef mBCSInvSpeed;
MethodRef mDuelACDie;
MethodRef mPSDuelKill;
MethodRef mPSValidKiller;
MethodRef mPSCheckDamage;
MethodRef mPSValidPVE;
MethodRef mBCSValidItemDamage;
MethodRef mInventoryOk;
MethodRef mRewardOk;
MethodRef mACMonSlow;
MethodRef mACMonMy;
MethodRef mACMonStatic;
MethodRef mObscuredStart;
MethodRef mObscuredDetected;
MethodRef mSpeedDetectorStart;
MethodRef mWallDetectorStart;
MethodRef mWallDetectorDetect;
MethodRef mInjectionStart;
MethodRef mInjectionDetected;
MethodRef mBarkDogEat;
MethodRef mSignatureOH;
MethodRef mSignaturePlatform;
MethodRef mZEvalExec;
MethodRef mNetworkKick;
MethodRef mNetworkBan;
MethodRef mNetworkClose;
MethodRef mCalcShotPoint;
MethodRef mBulletDamage;
MethodRef mBulletRaycast;
MethodRef mFPSRecoil;
MethodRef mFPSCalcRecoil;
MethodRef mRecoilMotionTick;
MethodRef mPSCalcRecoilCam;
MethodRef mPSSetRecoilAccuracy;
MethodRef mPSAccuracy;
MethodRef mSmoothShake;
MethodRef mSwayTick;
MethodRef mWeaponDeltaShot;
MethodRef mPSDamageMul;
MethodRef mPSReloadMul;
MethodRef mPSNeedAmmo;
MethodRef mWeaponEmptyClip;
MethodRef mShotgunTrace;
MethodRef mBurstWeaponShot;
MethodRef mWeaponCanShoot;
MethodRef mWeaponValidAnim;
MethodRef mGrenadeStart;
MethodRef mExplosion;
MethodRef mPSRealDamage;
MethodRef mPSApplyFlash;
MethodRef mPSDrawFlash;
MethodRef mPSFreeze;
MethodRef mPSSetSpeed;
MethodRef mPSRunSpeed;
MethodRef mPSHasPerk;
MethodRef mPSStamina;
MethodRef mPSGrounded;
MethodRef mBombReload;
MethodRef mHoldUpdate;
MethodRef mTerminalUpdate;
MethodRef mHoldPointUpdate;
MethodRef mOHTargets;
MethodRef mOHUpdate;
MethodRef mGameTypeNames;
MethodRef mPawnShowName;
MethodRef mGameTypeRadar;
MethodRef mPawnSetVisible;
MethodRef mDreadSmoke;
MethodRef mTrapUpdate;
MethodRef mFogUpdate;
MethodRef mFPSAnimateFov;
MethodRef mBotFire;
MethodRef mEnemyFire;
MethodRef mMonsterCreateHit;
MethodRef mMonsterInit;
MethodRef mEnemyRespawn;
MethodRef mLabAddSecret;
MethodRef mInterstitialShow;
MethodRef mXAdsIsTime;
MethodRef mMaxShowInter;
MethodRef mMaxShowAppOpen;
MethodRef mMaxShowBanner;
MethodRef mRewardIsReady;
MethodRef mMaxRewardReady;
MethodRef mRewardShow;
MethodRef mGPSAdsDelay;
MethodRef mRewardBoxDelay;
MethodRef mInventoryWeapon;
MethodRef mInventorySkin;
MethodRef mInventoryCanUse;
MethodRef mWeaponNeedUnlock;
MethodRef mWeaponNeedCareer;
MethodRef mWeaponUpgradeLocked;
MethodRef mSkinHasItem;
MethodRef mProfileHasItem;
MethodRef mAvatarCanUse;
MethodRef mPSSkinValid;
MethodRef mShopMoney;
MethodRef mShopRecalc;
MethodRef mGPSVip;
MethodRef mGUIExecute;
MethodRef mConsoleExecute;
MethodRef mSimEnable;
MethodRef mSimLag;
MethodRef mSimLoss;
MethodRef mMunGetPeer;
MethodRef mPeerGetSettings;
MethodRef mNetRestart;
MethodRef mNetScore;
MethodRef mNetSpawn;
MethodRef mBCSPlayer;
MethodRef mBCSCamera;
MethodRef mBCSHealth;
MethodRef mPawnTeam;
MethodRef mPawnHealth;
MethodRef mPSLocal;
MethodRef mPSName;
MethodRef mCompTransform;
MethodRef mTransformPosition;
MethodRef mTransformUp;
MethodRef mTransformRight;
MethodRef mTransformForward;
MethodRef mCameraProject;
MethodRef mScreenWidth;
MethodRef mScreenHeight;
MethodRef mObscuredFloat;

size_t offBCSPlayer = 0;
size_t offBCSNetwork = 0;
size_t offPCAutoAim = 0;
size_t offPCAutoForce = 0;
size_t offPCAutoHeli = 0;
size_t offPCSpread = 0;
size_t offPCAdditionalSpread = 0;
size_t offPCSniperSpread = 0;
size_t offPCJumpAccuracy = 0;
size_t offPCAutoFireDist = 0;
size_t offPCAutoFireAimDist = 0;
size_t offPCFullShotDelay = 0;
size_t offPCRegenDelta = 0;
size_t offFPSFov = 0;
size_t offTrapStart = 0;
size_t offTrapFull = 0;
size_t offMonsterHealth = 0;
size_t offEnemyHealth = 0;
size_t offLabConfig = 0;
size_t offLabSecret = 0;
size_t offConsoleShow = 0;
size_t offBulletDist = 0;
size_t offBulletFatal = 0;
size_t offBulletFalloff = 0;
size_t offBulletCanDamage = 0;
size_t offShotgunRounds = 0;
size_t offBurstShots = 0;
size_t offBurstDelta = 0;
size_t offGrenadeGuided = 0;
size_t offGrenadeSens = 0;
size_t offGrenadeDist = 0;
size_t offGrenadeAngle = 0;
size_t offGrenadeCollision = 0;
size_t offGrenadeCollisionTime = 0;
size_t offGrenadeRadius = 0;
size_t offExplosionRadius = 0;
size_t offHoldTime = 0;
size_t offTerminalMin = 0;
size_t offTerminalMax = 0;
size_t offHoldPointTime = 0;
size_t offHoldPointDelay = 0;
size_t offBombReload = 0;

void *origKubeBan = nullptr;
void *origOHBanned = nullptr;
void *origGPSBanPlayer = nullptr;
void *origGPSDetectCopy = nullptr;
void *origBCSInvSpeed = nullptr;
void *origDuelACDie = nullptr;
void *origPSDuelKill = nullptr;
void *origPSValidKiller = nullptr;
void *origPSCheckDamage = nullptr;
void *origPSValidPVE = nullptr;
void *origBCSValidItemDamage = nullptr;
void *origInventoryOk = nullptr;
void *origRewardOk = nullptr;
void *origACMonSlow = nullptr;
void *origACMonMy = nullptr;
void *origACMonStatic = nullptr;
void *origObscuredStart = nullptr;
void *origObscuredDetected = nullptr;
void *origSpeedDetectorStart = nullptr;
void *origWallDetectorStart = nullptr;
void *origWallDetectorDetect = nullptr;
void *origInjectionStart = nullptr;
void *origInjectionDetected = nullptr;
void *origBarkDogEat = nullptr;
void *origSignatureOH = nullptr;
void *origSignaturePlatform = nullptr;
void *origZEvalExec = nullptr;
void *origNetworkKick = nullptr;
void *origNetworkBan = nullptr;
void *origNetworkClose = nullptr;
void *origCalcShotPoint = nullptr;
void *origBulletDamage = nullptr;
void *origBulletRaycast = nullptr;
void *origFPSRecoil = nullptr;
void *origFPSCalcRecoil = nullptr;
void *origRecoilMotionTick = nullptr;
void *origPSCalcRecoilCam = nullptr;
void *origPSSetRecoilAccuracy = nullptr;
void *origPSAccuracy = nullptr;
void *origSmoothShake = nullptr;
void *origSwayTick = nullptr;
void *origWeaponDeltaShot = nullptr;
void *origPSDamageMul = nullptr;
void *origPSReloadMul = nullptr;
void *origPSNeedAmmo = nullptr;
void *origWeaponEmptyClip = nullptr;
void *origShotgunTrace = nullptr;
void *origBurstWeaponShot = nullptr;
void *origWeaponCanShoot = nullptr;
void *origWeaponValidAnim = nullptr;
void *origGrenadeStart = nullptr;
void *origExplosion = nullptr;
void *origPSRealDamage = nullptr;
void *origPSApplyFlash = nullptr;
void *origPSDrawFlash = nullptr;
void *origPSFreeze = nullptr;
void *origPSSetSpeed = nullptr;
void *origPSRunSpeed = nullptr;
void *origPSHasPerk = nullptr;
void *origPSStamina = nullptr;
void *origPSGrounded = nullptr;
void *origBombReload = nullptr;
void *origHoldUpdate = nullptr;
void *origTerminalUpdate = nullptr;
void *origHoldPointUpdate = nullptr;
void *origOHTargets = nullptr;
void *origOHUpdate = nullptr;
void *origGameTypeNames = nullptr;
void *origPawnShowName = nullptr;
void *origGameTypeRadar = nullptr;
void *origPawnSetVisible = nullptr;
void *origDreadSmoke = nullptr;
void *origTrapUpdate = nullptr;
void *origFogUpdate = nullptr;
void *origFPSAnimateFov = nullptr;
void *origBotFire = nullptr;
void *origEnemyFire = nullptr;
void *origMonsterCreateHit = nullptr;
void *origMonsterInit = nullptr;
void *origEnemyRespawn = nullptr;
void *origLabAddSecret = nullptr;
void *origInterstitialShow = nullptr;
void *origXAdsIsTime = nullptr;
void *origMaxShowInter = nullptr;
void *origMaxShowAppOpen = nullptr;
void *origMaxShowBanner = nullptr;
void *origRewardIsReady = nullptr;
void *origMaxRewardReady = nullptr;
void *origRewardShow = nullptr;
void *origGPSAdsDelay = nullptr;
void *origRewardBoxDelay = nullptr;
void *origInventoryWeapon = nullptr;
void *origInventorySkin = nullptr;
void *origInventoryCanUse = nullptr;
void *origWeaponNeedUnlock = nullptr;
void *origWeaponNeedCareer = nullptr;
void *origWeaponUpgradeLocked = nullptr;
void *origSkinHasItem = nullptr;
void *origProfileHasItem = nullptr;
void *origAvatarCanUse = nullptr;
void *origPSSkinValid = nullptr;
void *origShopMoney = nullptr;
void *origShopRecalc = nullptr;
void *origGPSVip = nullptr;
void *origGUIExecute = nullptr;
void *origConsoleExecute = nullptr;

bool enabled(int feature) {
    return feature > 0 && feature < FEAT_COUNT && gStateBool[feature].load();
}

float floatState(int feature) {
    return feature > 0 && feature < FEAT_COUNT ? gStateFloat[feature].load() : 0.0f;
}

int intState(int feature) {
    return feature > 0 && feature < FEAT_COUNT ? gStateInt[feature].load() : 0;
}

bool validOffset(size_t offset) {
    return offset != 0 && offset < 0x4000;
}

bool validStaticAddress(size_t address) {
    return address > 0x10000 && address != static_cast<size_t>(-1);
}

bool sane(void *ptr) {
    uintptr_t value = reinterpret_cast<uintptr_t>(ptr);
    return value > 0x10000 && (value & 7) == 0;
}

bool alive(void *object) {
    return sane(object);
}

double nowSec() {
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

MethodRef resolve(const char *image, const char *ns, const char *cls, const char *name, int args) {
    MethodRef result;
    result.ptr = Il2CppGetMethodOffset(image, ns, cls, name, args);
    result.info = Il2CppGetMethodInfo(image, ns, cls, name, args);
    return result;
}

MethodRef resolveTyped(const char *image, const char *ns, const char *cls, const char *name,
                       std::vector<const char *> types) {
    if (types.empty() || types.size() > 8) {
        return {};
    }
    char *args[8] = {};
    for (size_t i = 0; i < types.size(); ++i) {
        if (types[i] == nullptr) {
            return {};
        }
        args[i] = const_cast<char *>(types[i]);
    }
    int argsCount = static_cast<int>(types.size());
    MethodRef result;
    result.ptr = Il2CppGetMethodOffset(image, ns, cls, name, args, argsCount);
    result.info = Il2CppGetMethodInfo(image, ns, cls, name, argsCount);
    return result;
}

size_t fieldOffset(const char *image, const char *ns, const char *cls, const char *name) {
    size_t offset = Il2CppGetFieldOffset(image, ns, cls, name);
    return offset == static_cast<size_t>(-1) ? 0 : offset;
}

size_t fieldOffsetAny(const char *image, const char *name, const char *field, size_t fallback = 0) {
    const char *classes[] = {"PlayerConfig", "BattleControllerScript", "PlayerScript", "FPSCamera",
                             "TrapVisibility", "MonsterScript", "EnemyScript", "Laboratory",
                             "GUIConsole", "BulletScript", "ShotgunBulletScript", "BurstWeaponScript",
                             "NetGrenadeScript", "ExplosionScript", "ItemActivateByHold",
                             "TerminalScript", "HoldPointScript", "BombScript"};
    const char *namespaces[] = {"", "kube", "kube.data", "UnityEngine"};
    for (const char *ns : namespaces) {
        size_t offset = fieldOffset(image, ns, classes[0], field);
        if (offset != 0) {
            return offset;
        }
        for (const char *cls : classes) {
            offset = fieldOffset(image, ns, cls, field);
            if (offset != 0) {
                return offset;
            }
        }
    }
    return fallback;
}

void *staticFieldObject(const char *image, const char *ns, const char *cls, const char *name) {
    size_t address = Il2CppGetStaticFieldOffset(image, ns, cls, name);
    if (!validStaticAddress(address)) {
        return nullptr;
    }
    void *value = *reinterpret_cast<void **>(address);
    return sane(value) ? value : nullptr;
}

void *staticFieldObjectAny(const char *cls, const char *name) {
    void *value = staticFieldObject(kGameImage, "kube", cls, name);
    if (value != nullptr) {
        return value;
    }
    value = staticFieldObject(kGameImage, "", cls, name);
    if (value != nullptr) {
        return value;
    }
    return staticFieldObject(kGameImage, "kube.data", cls, name);
}

bool installHook(const MethodRef &method, void **original, void *replacement) {
    if (!method.valid() || replacement == nullptr || original == nullptr) {
        return false;
    }
    if (gHooked.find(method.ptr) != gHooked.end()) {
        return true;
    }
    if (!hookreg::claimHook(method.ptr, hookreg::OwnerReference)) {
        return false;
    }
    if (DobbyHook(method.ptr, replacement, original) == 0) {
        gHooked.insert(method.ptr);
        return true;
    }
    hookreg::releaseHook(method.ptr, hookreg::OwnerReference);
    return false;
}

template <typename T> T originalAs(void *original) {
    return reinterpret_cast<T>(original);
}

template <typename T> T callAs(void *ptr, const MethodInfo *info) {
    return reinterpret_cast<T (*)(const MethodInfo *)>(ptr)(info);
}

template <typename T, typename A> T callAs(void *ptr, A a, const MethodInfo *info) {
    return reinterpret_cast<T (*)(A, const MethodInfo *)>(ptr)(a, info);
}

void *getBCS() {
    void *value = staticFieldObject(kGameImage, "kube", "Kube", "BCS");
    return alive(value) ? value : nullptr;
}

void *getLocalPlayer() {
    void *bcs = getBCS();
    if (!alive(bcs) || !validOffset(offBCSPlayer)) {
        return nullptr;
    }
    void *value = *reinterpret_cast<void **>(reinterpret_cast<uintptr_t>(bcs) + offBCSPlayer);
    return sane(value) ? value : nullptr;
}

void *callGetPlayerConfig() {
    if (!mBCSPlayer.valid()) {
        return nullptr;
    }
    using GetConfigFn = void *(*)(const MethodInfo *);
    void *value = originalAs<GetConfigFn>(mBCSPlayer.ptr)(mBCSPlayer.info);
    return sane(value) ? value : nullptr;
}

Vec3 getObjectPosition(void *component) {
    if (!alive(component) || !mCompTransform.valid() || !mTransformPosition.valid()) {
        return Vec3{0.0f, 0.0f, 0.0f};
    }
    using TransformFn = void *(*)(void *, const MethodInfo *);
    using PositionFn = Vec3 (*)(void *, const MethodInfo *);
    void *transform = originalAs<TransformFn>(mCompTransform.ptr)(component, mCompTransform.info);
    return alive(transform) ? originalAs<PositionFn>(mTransformPosition.ptr)(transform, mTransformPosition.info) : Vec3{0.0f, 0.0f, 0.0f};
}

Vec3 getObjectDirection(void *component, const MethodRef &method) {
    if (!alive(component) || !mCompTransform.valid() || !method.valid()) {
        return Vec3{0.0f, 1.0f, 0.0f};
    }
    using TransformFn = void *(*)(void *, const MethodInfo *);
    using DirectionFn = Vec3 (*)(void *, const MethodInfo *);
    void *transform = originalAs<TransformFn>(mCompTransform.ptr)(component, mCompTransform.info);
    return alive(transform) ? originalAs<DirectionFn>(method.ptr)(transform, method.info) : Vec3{0.0f, 1.0f, 0.0f};
}

Vec3 vAdd(Vec3 a, Vec3 b) {
    return Vec3{a.x + b.x, a.y + b.y, a.z + b.z};
}

Vec3 vSub(Vec3 a, Vec3 b) {
    return Vec3{a.x - b.x, a.y - b.y, a.z - b.z};
}

Vec3 vScale(Vec3 a, float scale) {
    return Vec3{a.x * scale, a.y * scale, a.z * scale};
}

float vDot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

float vLength(Vec3 a) {
    return std::sqrt(vDot(a, a));
}

Vec3 vNormalize(Vec3 a) {
    float length = vLength(a);
    return length > 0.00001f ? vScale(a, 1.0f / length) : Vec3{0.0f, 0.0f, 1.0f};
}

bool projectWorld(void *camera, int width, int height, Vec3 world, float &x, float &y, float &depth) {
    if (!alive(camera) || !mCameraProject.valid() || width <= 0 || height <= 0) {
        return false;
    }
    using ProjectFn = Vec3 (*)(void *, Vec3, const MethodInfo *);
    Vec3 screen = originalAs<ProjectFn>(mCameraProject.ptr)(camera, world, mCameraProject.info);
    depth = screen.z;
    x = screen.x / static_cast<float>(width);
    y = 1.0f - screen.y / static_cast<float>(height);
    return screen.z > 0.01f;
}

int getPawnHealth(void *pawn) {
    if (!alive(pawn) || !mPawnHealth.valid()) {
        return 0;
    }
    using HealthFn = int (*)(void *, const MethodInfo *);
    return originalAs<HealthFn>(mPawnHealth.ptr)(pawn, mPawnHealth.info);
}

int getPawnTeam(void *pawn) {
    if (!alive(pawn) || !mPawnTeam.valid()) {
        return -1;
    }
    using TeamFn = int (*)(void *, const MethodInfo *);
    return originalAs<TeamFn>(mPawnTeam.ptr)(pawn, mPawnTeam.info);
}

bool isLocalPlayer(void *player) {
    if (!alive(player) || !mPSLocal.valid()) {
        return true;
    }
    using LocalFn = bool (*)(void *, const MethodInfo *);
    return originalAs<LocalFn>(mPSLocal.ptr)(player, mPSLocal.info);
}

std::string getPawnName(void *pawn) {
    if (!alive(pawn) || !mPSName.valid()) {
        return std::string();
    }
    using NameFn = Il2CppString *(*)(void *, const MethodInfo *);
    Il2CppString *value = originalAs<NameFn>(mPSName.ptr)(pawn, mPSName.info);
    if (!sane(value)) {
        return std::string();
    }
    const char *chars = value->CString();
    if (chars == nullptr) {
        return std::string();
    }
    std::string result(chars);
    for (size_t i = 0; i < result.size(); ++i) {
        if (result[i] == '|' || result[i] == '\n' || result[i] == '\r') {
            result[i] = ' ';
        }
    }
    return result;
}

void **getPawnTargets(void *bcs) {
    if (!alive(bcs) || !mOHTargets.valid()) {
        return nullptr;
    }
    using TargetsFn = void **(*)(void *, const MethodInfo *);
    void *value = originalAs<TargetsFn>(mOHTargets.ptr)(bcs, mOHTargets.info);
    return sane(value) ? reinterpret_cast<void **>(value) : nullptr;
}

void *getCamera() {
    void *bcs = getBCS();
    if (!alive(bcs) || !mBCSCamera.valid()) {
        return nullptr;
    }
    using CameraFn = void *(*)(void *, const MethodInfo *);
    void *camera = originalAs<CameraFn>(mBCSCamera.ptr)(bcs, mBCSCamera.info);
    return alive(camera) ? camera : nullptr;
}

int getScreenSize(int &width, int &height) {
    if (!mScreenWidth.valid() || !mScreenHeight.valid()) {
        return 0;
    }
    using IntFn = int (*)(const MethodInfo *);
    width = originalAs<IntFn>(mScreenWidth.ptr)(mScreenWidth.info);
    height = originalAs<IntFn>(mScreenHeight.ptr)(mScreenHeight.info);
    return width > 0 && height > 0 ? 1 : 0;
}

ObscuredFloatVal makeObscuredFloat(float value) {
    ObscuredFloatVal result{};
    result.fakeValue = value;
    result.inited = 1;
    if (mObscuredFloat.valid()) {
        using ConvertFn = ObscuredFloatVal (*)(float, const MethodInfo *);
        result = originalAs<ConvertFn>(mObscuredFloat.ptr)(value, mObscuredFloat.info);
    }
    return result;
}

void setObscuredFloat(void *object, size_t offset, float value) {
    if (sane(object) && validOffset(offset)) {
        *reinterpret_cast<ObscuredFloatVal *>(reinterpret_cast<uintptr_t>(object) + offset) = makeObscuredFloat(value);
    }
}

void setFloat(void *object, size_t offset, float value) {
    if (sane(object) && validOffset(offset)) {
        *reinterpret_cast<float *>(reinterpret_cast<uintptr_t>(object) + offset) = value;
    }
}

void setBool(void *object, size_t offset, bool value) {
    if (sane(object) && validOffset(offset)) {
        *reinterpret_cast<bool *>(reinterpret_cast<uintptr_t>(object) + offset) = value;
    }
}

void setInt(void *object, size_t offset, int value) {
    if (sane(object) && validOffset(offset)) {
        *reinterpret_cast<int *>(reinterpret_cast<uintptr_t>(object) + offset) = value;
    }
}

std::string readText() {
    std::lock_guard<std::mutex> lock(gTextMutex);
    return gText;
}

void pushBulletTracer(Vec3 start, Vec3 direction, Vec3 end) {
    if (!enabled(FEAT_ESP_BULLET_TRACE)) {
        return;
    }
    std::lock_guard<std::mutex> lock(gTrackMutex);
    double time = nowSec();
    if (!gBulletTracers.empty()) {
        BulletTracer &last = gBulletTracers.back();
        if (time - last.time < 0.008 && vLength(vSub(last.end, end)) < 0.08f) {
            return;
        }
    }
    gBulletTracers.push_back(BulletTracer{vAdd(start, vScale(vNormalize(direction), 0.4f)), end, time});
    if (gBulletTracers.size() > 16) {
        gBulletTracers.erase(gBulletTracers.begin());
    }
}

Vec3 chooseAimPoint(Vec3 origin, Vec3 direction) {
    void *bcs = getBCS();
    void **targets = getPawnTargets(bcs);
    if (!sane(reinterpret_cast<void *>(targets))) {
        return vAdd(origin, vScale(direction, 100.0f));
    }
    uint32_t length = *reinterpret_cast<uint32_t *>(reinterpret_cast<uintptr_t>(targets) + 0x18);
    if (length > 256) {
        length = 256;
    }
    void **items = reinterpret_cast<void **>(reinterpret_cast<uintptr_t>(targets) + 0x20);
    if (!sane(reinterpret_cast<void *>(items))) {
        return vAdd(origin, vScale(direction, 100.0f));
    }
    void *local = getLocalPlayer();
    int localTeam = isLocalPlayer(local) && mPawnTeam.valid() ? getPawnTeam(local) : -1;
    float maxAngle = floatState(FEAT_AIM_FOV) * 0.01745329252f;
    float bestScore = -1.0f;
    Vec3 best = vAdd(origin, vScale(direction, 100.0f));
    Vec3 up = Vec3{0.0f, 1.0f, 0.0f};
    for (uint32_t i = 0; i < length; ++i) {
        void *pawn = items[i];
        if (!alive(pawn) || getPawnHealth(pawn) <= 0) {
            continue;
        }
        if (localTeam != -1 && getPawnTeam(pawn) == localTeam) {
            continue;
        }
        Vec3 position = getObjectPosition(pawn);
        Vec3 offset = vSub(position, origin);
        float distance = vLength(offset);
        if (distance < 0.1f || distance > 300.0f) {
            continue;
        }
        float cosine = vDot(vNormalize(offset), direction);
        if (cosine < std::cos(maxAngle)) {
            continue;
        }
        float score = cosine * 1000.0f - distance;
        if (score > bestScore) {
            bestScore = score;
            best = vAdd(position, vScale(up, 1.55f));
        }
    }
    return best;
}

void refreshEsp() {
    std::vector<std::string> lines;
    bool anyEsp = enabled(FEAT_ESP_BOX) || enabled(FEAT_ESP_BOX3D) || enabled(FEAT_ESP_LINE) ||
                  enabled(FEAT_ESP_HEALTH) || enabled(FEAT_ESP_NAME) || enabled(FEAT_ESP_DISTANCE) ||
                  enabled(FEAT_ESP_SKELETON) || enabled(FEAT_ESP_LOOK_DIR) || enabled(FEAT_ESP_TRAIL);
    if (anyEsp) {
        void *bcs = getBCS();
        void *camera = getCamera();
        void *local = getLocalPlayer();
        void **targets = getPawnTargets(bcs);
        int width = 0;
        int height = 0;
        Vec3 localPos = alive(local) ? getObjectPosition(local) : Vec3{0.0f, 0.0f, 0.0f};
        if (sane(reinterpret_cast<void *>(targets)) && camera != nullptr && getScreenSize(width, height)) {
            uint32_t length = *reinterpret_cast<uint32_t *>(reinterpret_cast<uintptr_t>(targets) + 0x18);
            if (length > 64) {
                length = 64;
            }
            void **items = reinterpret_cast<void **>(reinterpret_cast<uintptr_t>(targets) + 0x20);
            if (!sane(reinterpret_cast<void *>(items))) {
                length = 0;
            }
            float offsetX = static_cast<float>(intState(FEAT_ESP_OFF_X)) / 100.0f;
            float offsetY = static_cast<float>(intState(FEAT_ESP_OFF_Y)) / 100.0f;
            int localTeam = isLocalPlayer(local) && mPawnTeam.valid() ? getPawnTeam(local) : -1;
            for (uint32_t i = 0; i < length; ++i) {
                void *pawn = items[i];
                if (!alive(pawn) || pawn == local || getPawnHealth(pawn) <= 0) {
                    continue;
                }
                if (localTeam != -1 && getPawnTeam(pawn) == localTeam) {
                    continue;
                }
                Vec3 feet = getObjectPosition(pawn);
                Vec3 head = vAdd(feet, Vec3{0.0f, 1.75f, 0.0f});
                float cx = 0.0f;
                float top = 0.0f;
                float bottom = 0.0f;
                float depth = 0.0f;
                float headX = 0.0f;
                float headY = 0.0f;
                float headDepth = 0.0f;
                if (!projectWorld(camera, width, height, feet, cx, bottom, depth) ||
                    !projectWorld(camera, width, height, head, headX, top, headDepth)) {
                    continue;
                }
                cx += offsetX;
                headX += offsetX;
                top += offsetY;
                bottom += offsetY;
                if (cx < -0.2f || cx > 1.2f || top > 1.2f || bottom < -0.2f) {
                    continue;
                }
                float boxHeight = std::fabs(bottom - top);
                float halfWidth = boxHeight * 0.19f;
                std::string corners;
                int has3d = 0;
                if (enabled(FEAT_ESP_BOX3D)) {
                    Vec3 right = getObjectDirection(pawn, mTransformRight);
                    Vec3 forward = getObjectDirection(pawn, mTransformForward);
                    Vec3 rOff = vScale(right, 0.42f);
                    Vec3 fOff = vScale(forward, 0.42f);
                    Vec3 uOff = Vec3{0.0f, 1.75f, 0.0f};
                    Vec3 c3d[8] = {
                            vAdd(vSub(feet, rOff), fOff),
                            vAdd(vAdd(feet, rOff), fOff),
                            vSub(vAdd(feet, rOff), fOff),
                            vSub(vSub(feet, rOff), fOff),
                            vAdd(vAdd(vSub(feet, rOff), fOff), uOff),
                            vAdd(vAdd(vAdd(feet, rOff), fOff), uOff),
                            vAdd(vSub(vAdd(feet, rOff), fOff), uOff),
                            vAdd(vSub(vSub(feet, rOff), fOff), uOff)
                    };
                    char cbuf[64];
                    bool allOk = true;
                    for (int ci = 0; ci < 8; ++ci) {
                        float nx = 0.0f;
                        float ny = 0.0f;
                        float nd = 0.0f;
                        if (!projectWorld(camera, width, height, c3d[ci], nx, ny, nd)) {
                            allOk = false;
                            break;
                        }
                        if (ci > 0) {
                            corners.push_back(',');
                        }
                        snprintf(cbuf, sizeof(cbuf), "%.5f,%.5f", nx, ny);
                        corners += cbuf;
                    }
                    if (allOk) {
                        has3d = 1;
                    } else {
                        corners.clear();
                    }
                }
                std::string skeleton;
                int hasSkel = 0;
                if (enabled(FEAT_ESP_SKELETON)) {
                    char buffer[384];
                    float mid = (top + bottom) * 0.5f;
                    float shoulder = top + boxHeight * 0.26f;
                    float hip = top + boxHeight * 0.58f;
                    snprintf(buffer, sizeof(buffer), "%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f",
                             cx, shoulder, cx - halfWidth, shoulder, cx + halfWidth, shoulder,
                             cx - halfWidth, hip, cx + halfWidth, hip, cx - halfWidth * 0.7f, bottom,
                             cx + halfWidth * 0.7f, bottom, cx, mid);
                    skeleton = buffer;
                    hasSkel = 1;
                }
                std::string look;
                int hasLook = 0;
                if (enabled(FEAT_ESP_LOOK_DIR)) {
                    Vec3 forward = getObjectDirection(pawn, mTransformForward);
                    Vec3 tip = vAdd(head, vScale(vNormalize(forward), 1.2f));
                    float lx = 0.0f;
                    float ly = 0.0f;
                    float ld = 0.0f;
                    if (projectWorld(camera, width, height, tip, lx, ly, ld)) {
                        char buffer[96];
                        snprintf(buffer, sizeof(buffer), "%.5f,%.5f,%.5f,%.5f", headX, top, lx, ly);
                        look = buffer;
                        hasLook = 1;
                    }
                }
                if (enabled(FEAT_ESP_TRAIL)) {
                    uintptr_t key = reinterpret_cast<uintptr_t>(pawn);
                    double time = nowSec();
                    std::string trailLine;
                    {
                        std::lock_guard<std::mutex> lock(gTrackMutex);
                        EnemyTrack &track = gEnemyTracks[key];
                        if (track.valid) {
                            float tx1 = 0.0f;
                            float ty1 = 0.0f;
                            float td1 = 0.0f;
                            float tx2 = 0.0f;
                            float ty2 = 0.0f;
                            float td2 = 0.0f;
                            if (projectWorld(camera, width, height, track.previous, tx1, ty1, td1) &&
                                projectWorld(camera, width, height, track.pos, tx2, ty2, td2)) {
                                char tbuf[96];
                                snprintf(tbuf, sizeof(tbuf), "P|1|%.5f,%.5f,%.5f,%.5f|", tx1, ty1, tx2, ty2);
                                trailLine = tbuf;
                            }
                        }
                        if (time - track.time > 0.08) {
                            track.previous = track.valid ? track.pos : feet;
                            track.pos = feet;
                            track.time = time;
                            track.valid = true;
                        }
                    }
                    if (!trailLine.empty()) {
                        lines.push_back(trailLine);
                    }
                }
                char line[192];
                int hp = enabled(FEAT_ESP_HEALTH) ? getPawnHealth(pawn) : 0;
                int maxHp = enabled(FEAT_ESP_HEALTH) ? 100 : 0;
                float distance = enabled(FEAT_ESP_DISTANCE) ? vLength(vSub(feet, localPos)) : 0.0f;
                int kind = localTeam != -1 && getPawnTeam(pawn) != localTeam ? 1 : 0;
                snprintf(line, sizeof(line), "E|%.5f|%.5f|%.5f|%.5f|%.5f|%.5f|%.1f|%d|%d|%d|%d|",
                         cx, top, bottom, halfWidth, headX, headY, distance, hp, maxHp, kind, has3d);
                std::string entry(line);
                entry += corners;
                entry += (hasSkel != 0 ? "|1|" : "|0|");
                entry += skeleton;
                entry += (hasLook != 0 ? "|1|" : "|0|");
                entry += look;
                entry += "|";
                if (enabled(FEAT_ESP_NAME)) {
                    entry += getPawnName(pawn);
                }
                lines.push_back(entry);
            }
        }
    }
    if (enabled(FEAT_ESP_BULLET_TRACE)) {
        std::lock_guard<std::mutex> lock(gTrackMutex);
        double time = nowSec();
        for (size_t i = 0; i < gBulletTracers.size(); ++i) {
            const BulletTracer &tracer = gBulletTracers[i];
            if (time - tracer.time > 0.8) {
                continue;
            }
            float x1 = 0.0f;
            float y1 = 0.0f;
            float d1 = 0.0f;
            float x2 = 0.0f;
            float y2 = 0.0f;
            float d2 = 0.0f;
            void *camera = getCamera();
            int width = 0;
            int height = 0;
            if (camera == nullptr || !getScreenSize(width, height) ||
                !projectWorld(camera, width, height, tracer.start, x1, y1, d1) ||
                !projectWorld(camera, width, height, tracer.end, x2, y2, d2)) {
                continue;
            }
            char line[128];
            snprintf(line, sizeof(line), "B|%.5f|%.5f|%.5f|%.5f|%.3f|%.3f|%d|", x1, y1, x2, y2,
                     1.0, 1.0, 1);
            lines.push_back(line);
        }
    }
    std::lock_guard<std::mutex> lock(gEspMutex);
    gEspLines.swap(lines);
}

void applyPlayerConfig() {
    void *config = callGetPlayerConfig();
    if (!sane(config)) {
        return;
    }
    float aimFov = floatState(FEAT_AIM_FOV);
    float silentFov = floatState(FEAT_SILENT_FOV);
    setObscuredFloat(config, offPCAutoAim, enabled(FEAT_AIMBOT) || enabled(FEAT_SILENT_AIM) ? aimFov : 0.0f);
    setObscuredFloat(config, offPCAutoHeli, enabled(FEAT_AIMBOT) || enabled(FEAT_SILENT_AIM) ? aimFov : 0.0f);
    setObscuredFloat(config, offPCAutoForce, enabled(FEAT_AIMBOT) || enabled(FEAT_SILENT_AIM) ? 2.5f : 0.0f);
    setFloat(config, offPCSpread, enabled(FEAT_NO_SPREAD) ? 0.0f : 1.0f);
    setFloat(config, offPCAdditionalSpread, enabled(FEAT_NO_SPREAD) ? 0.0f : 1.0f);
    setFloat(config, offPCSniperSpread, enabled(FEAT_NO_SPREAD) ? 0.0f : 1.0f);
    setFloat(config, offPCJumpAccuracy, enabled(FEAT_NO_SPREAD) ? 0.0f : 1.0f);
    setObscuredFloat(config, offPCAutoFireDist, enabled(FEAT_AUTOFIRE) ? 250.0f : 0.0f);
    setObscuredFloat(config, offPCAutoFireAimDist, enabled(FEAT_AUTOFIRE) ? 250.0f : 0.0f);
    setFloat(config, offPCFullShotDelay, floatState(FEAT_FIRE_RATE) > 1.05f ? 0.0f : 0.2f);
    setFloat(config, offPCRegenDelta, enabled(FEAT_INF_STAMINA) ? 50.0f : 1.0f);
    (void)silentFov;
}

void applyTick() {
    double time = nowSec();
    double previous = gLastTick.load();
    if (time - previous < 0.016) {
        return;
    }
    gLastTick.store(time);
    applyPlayerConfig();
    if (validStaticAddress(offConsoleShow)) {
        *reinterpret_cast<bool *>(offConsoleShow) = enabled(FEAT_DEV_CONSOLE);
    }
    if (validOffset(offFPSFov) && floatState(FEAT_FOV_VAL) > 0.0f) {
        void *camera = getCamera();
        setFloat(camera, offFPSFov, floatState(FEAT_FOV_VAL));
    }
}

void handleActions() {
    if (gReqRetry.exchange(false)) {
        gInstalled.store(false);
        gReady.store(false);
    }
    if (gReqTeleportUp.exchange(false)) {
        void *player = getLocalPlayer();
        if (alive(player)) {
            Vec3 position = getObjectPosition(player);
            position.y += 10.0f;
            if (mCompTransform.valid()) {
                using TransformFn = void *(*)(void *, const MethodInfo *);
                void *transform = originalAs<TransformFn>(mCompTransform.ptr)(player, mCompTransform.info);
                if (alive(transform)) {
                    const MethodInfo *info = Il2CppGetMethodInfo(kCoreImage, "UnityEngine", "Transform", "set_position", 1);
                    void *setter = Il2CppGetMethodOffset(kCoreImage, "UnityEngine", "Transform", "set_position", 1);
                    if (setter != nullptr && info != nullptr) {
                        reinterpret_cast<void (*)(void *, Vec3, const MethodInfo *)>(setter)(transform, position, info);
                    }
                }
            }
        }
    }
    std::string text = readText();
    if (gReqExecCmd.exchange(false)) {
        if (mGUIExecute.valid() && !text.empty()) {
            using StringFn = void (*)(Il2CppString *, const MethodInfo *);
            originalAs<StringFn>(mGUIExecute.ptr)(Il2CppString::Create(text.c_str()), mGUIExecute.info);
        }
    }
    if (gReqExecLua.exchange(false)) {
        if (mZEvalExec.valid() && !text.empty()) {
            using StringFn = void *(*)(Il2CppString *, void *, const MethodInfo *);
            originalAs<StringFn>(mZEvalExec.ptr)(Il2CppString::Create(text.c_str()), nullptr, mZEvalExec.info);
        }
    }
    void *network = nullptr;
    if (enabled(FEAT_FAKE_LAG) && mSimEnable.valid()) {
        void *peer = nullptr;
        if (mMunGetPeer.valid()) {
            using PeerFn = void *(*)(const MethodInfo *);
            peer = originalAs<PeerFn>(mMunGetPeer.ptr)(mMunGetPeer.info);
        }
        if (alive(peer) && mPeerGetSettings.valid()) {
            using SettingsFn = void *(*)(void *, const MethodInfo *);
            network = originalAs<SettingsFn>(mPeerGetSettings.ptr)(peer, mPeerGetSettings.info);
        }
    }
    if (alive(network)) {
        if (mSimEnable.valid()) {
            using BoolSetter = void (*)(void *, bool, const MethodInfo *);
            originalAs<BoolSetter>(mSimEnable.ptr)(network, true, mSimEnable.info);
        }
        if (mSimLag.valid()) {
            using IntSetter = void (*)(void *, int, const MethodInfo *);
            originalAs<IntSetter>(mSimLag.ptr)(network, intState(FEAT_FAKE_LAG_MS), mSimLag.info);
        }
        if (mSimLoss.valid()) {
            using IntSetter = void (*)(void *, int, const MethodInfo *);
            originalAs<IntSetter>(mSimLoss.ptr)(network, 0, mSimLoss.info);
        }
    }
    void *bcs = getBCS();
    void *networkObject = nullptr;
    if (alive(bcs) && validOffset(offBCSNetwork)) {
        networkObject = *reinterpret_cast<void **>(reinterpret_cast<uintptr_t>(bcs) + offBCSNetwork);
    }
    if (!alive(networkObject)) {
        return;
    }
    if (gReqClaimMaster.exchange(false) && mMunGetPeer.valid()) {
        using PlayerFn = void *(*)(const MethodInfo *);
        void *player = originalAs<PlayerFn>(mMunGetPeer.ptr)(mMunGetPeer.info);
        if (alive(player)) {
            using MasterFn = void (*)(void *, void *, const MethodInfo *);
            MethodRef setMaster = resolve(kGameImage, "", "MunityNetwork", "SetMasterClient", 1);
            if (setMaster.valid()) {
                originalAs<MasterFn>(setMaster.ptr)(player, player, setMaster.info);
            }
        }
    }
    if (gReqRestartRound.exchange(false) && mNetRestart.valid()) {
        using RestartFn = void (*)(void *, int, const MethodInfo *);
        originalAs<RestartFn>(mNetRestart.ptr)(networkObject, 0, mNetRestart.info);
    }
    if (gReqAddScore.exchange(false) && mNetScore.valid()) {
        using ScoreFn = void (*)(void *, int, int, const MethodInfo *);
        originalAs<ScoreFn>(mNetScore.ptr)(networkObject, 10, 0, mNetScore.info);
    }
    if (gReqSpawnMonster.exchange(false) && mNetSpawn.valid()) {
        void *player = getLocalPlayer();
        if (alive(player)) {
            using SpawnFn = void (*)(void *, Il2CppString *, Vec3, const MethodInfo *);
            Vec3 position = getObjectPosition(player);
            position.y += 3.0f;
            originalAs<SpawnFn>(mNetSpawn.ptr)(networkObject, Il2CppString::Create("Zombie"), position, mNetSpawn.info);
        }
    }
}

void hk_KubeBan(int32_t reason, const MethodInfo *method) {
    if (enabled(FEAT_ANTIBAN)) {
        return;
    }
    originalAs<void (*)(int32_t, const MethodInfo *)>(origKubeBan)(reason, method);
}

void hk_OHBanned(void *self, int32_t reason, const MethodInfo *method) {
    if (enabled(FEAT_ANTIBAN)) {
        return;
    }
    originalAs<void (*)(void *, int32_t, const MethodInfo *)>(origOHBanned)(self, reason, method);
}

void hk_GPSBanPlayer(void *self, void *info, const MethodInfo *method) {
    if (enabled(FEAT_ANTIBAN)) {
        return;
    }
    originalAs<void (*)(void *, void *, const MethodInfo *)>(origGPSBanPlayer)(self, info, method);
}

void hk_GPSDetectCopy(void *self, const MethodInfo *method) {
    if (enabled(FEAT_ANTIBAN)) {
        return;
    }
    originalAs<void (*)(void *, const MethodInfo *)>(origGPSDetectCopy)(self, method);
}

void hk_BCSInvSpeed(void *self, const MethodInfo *method) {
    if (enabled(FEAT_ANTIBAN)) {
        return;
    }
    originalAs<void (*)(void *, const MethodInfo *)>(origBCSInvSpeed)(self, method);
}

bool hk_DuelACDie(void *self, void *player, const MethodInfo *method) {
    if (enabled(FEAT_ANTIBAN)) {
        return false;
    }
    return originalAs<bool (*)(void *, void *, const MethodInfo *)>(origDuelACDie)(self, player, method);
}

bool hk_PSDuelKill(void *self, void *info, const MethodInfo *method) {
    if (enabled(FEAT_ANTIBAN)) {
        return false;
    }
    return originalAs<bool (*)(void *, void *, const MethodInfo *)>(origPSDuelKill)(self, info, method);
}

bool hk_PSValidKiller(void *self, void *killer, int16_t weapon, const MethodInfo *method) {
    if (enabled(FEAT_ANTIBAN)) {
        return true;
    }
    return originalAs<bool (*)(void *, void *, int16_t, const MethodInfo *)>(origPSValidKiller)(self, killer, weapon, method);
}

bool hk_PSCheckDamage(void *self, int16_t a, int16_t b, float c, float d, const MethodInfo *method) {
    if (enabled(FEAT_ANTIBAN)) {
        return true;
    }
    return originalAs<bool (*)(void *, int16_t, int16_t, float, float, const MethodInfo *)>(origPSCheckDamage)(self, a, b, c, d, method);
}

bool hk_PSValidPVE(void *self, void *killer, int16_t weapon, const MethodInfo *method) {
    if (enabled(FEAT_ANTIBAN)) {
        return true;
    }
    return originalAs<bool (*)(void *, void *, int16_t, const MethodInfo *)>(origPSValidPVE)(self, killer, weapon, method);
}

bool hk_BCSValidItemDamage(void *self, void *target, int32_t killerId, Vec3 position, int16_t weapon, const MethodInfo *method) {
    if (enabled(FEAT_ANTIBAN)) {
        return true;
    }
    return originalAs<bool (*)(void *, void *, int32_t, Vec3, int16_t, const MethodInfo *)>(origBCSValidItemDamage)(self, target, killerId, position, weapon, method);
}

bool hk_InventoryOk(void *self, const MethodInfo *method) {
    if (enabled(FEAT_ANTIBAN)) {
        return true;
    }
    return originalAs<bool (*)(void *, const MethodInfo *)>(origInventoryOk)(self, method);
}

bool hk_RewardOk(void *self, const MethodInfo *method) {
    if (enabled(FEAT_ANTIBAN)) {
        return true;
    }
    return originalAs<bool (*)(void *, const MethodInfo *)>(origRewardOk)(self, method);
}

void hk_ACMonSlow(void *self, const MethodInfo *method) {
    if (!enabled(FEAT_ANTIBAN)) {
        originalAs<void (*)(void *, const MethodInfo *)>(origACMonSlow)(self, method);
    }
}

void hk_ACMonMy(void *self, const MethodInfo *method) {
    if (!enabled(FEAT_ANTIBAN)) {
        originalAs<void (*)(void *, const MethodInfo *)>(origACMonMy)(self, method);
    }
}

void hk_ACMonStatic(const MethodInfo *method) {
    if (!enabled(FEAT_ANTIBAN)) {
        originalAs<void (*)(const MethodInfo *)>(origACMonStatic)(method);
    }
}

void hk_ObscuredStart(void *self, void *callback, const MethodInfo *method) {
    if (!enabled(FEAT_ANTIBAN)) {
        originalAs<void (*)(void *, void *, const MethodInfo *)>(origObscuredStart)(self, callback, method);
    }
}

void hk_ObscuredDetected(void *self, const MethodInfo *method) {
    if (!enabled(FEAT_ANTIBAN)) {
        originalAs<void (*)(void *, const MethodInfo *)>(origObscuredDetected)(self, method);
    }
}

void hk_SpeedDetectorStart(void *self, void *callback, float a, uint8_t b, int c, const MethodInfo *method) {
    if (!enabled(FEAT_ANTIBAN)) {
        originalAs<void (*)(void *, void *, float, uint8_t, int, const MethodInfo *)>(origSpeedDetectorStart)(self, callback, a, b, c, method);
    }
}

void hk_WallDetectorStart(void *self, void *callback, void *position, const MethodInfo *method) {
    if (!enabled(FEAT_ANTIBAN)) {
        originalAs<void (*)(void *, void *, void *, const MethodInfo *)>(origWallDetectorStart)(self, callback, position, method);
    }
}

void hk_WallDetectorDetect(void *self, const MethodInfo *method) {
    if (!enabled(FEAT_ANTIBAN)) {
        originalAs<void (*)(void *, const MethodInfo *)>(origWallDetectorDetect)(self, method);
    }
}

void hk_InjectionStart(void *self, void *callback, const MethodInfo *method) {
    if (!enabled(FEAT_ANTIBAN)) {
        originalAs<void (*)(void *, void *, const MethodInfo *)>(origInjectionStart)(self, callback, method);
    }
}

void hk_InjectionDetected(void *self, const MethodInfo *method) {
    if (!enabled(FEAT_ANTIBAN)) {
        originalAs<void (*)(void *, const MethodInfo *)>(origInjectionDetected)(self, method);
    }
}

bool hk_BarkDogEat(const MethodInfo *method) {
    if (enabled(FEAT_BARKDOG_BYPASS)) {
        return true;
    }
    return originalAs<bool (*)(const MethodInfo *)>(origBarkDogEat)(method);
}

void *hk_ZEvalExec(Il2CppString *code, void *context, const MethodInfo *method) {
    if (enabled(FEAT_LUA_MONITOR) && code != nullptr) {
        ALOGD("ZEval Exec: %s", code->CString());
    }
    return originalAs<void *(*)(Il2CppString *, void *, const MethodInfo *)>(origZEvalExec)(code, context, method);
}

void hk_NetworkKick(void *self, void *player, void *info, const MethodInfo *method) {
    if (enabled(FEAT_ANTIBAN) || enabled(FEAT_ANTIKICK)) {
        return;
    }
    originalAs<void (*)(void *, void *, void *, const MethodInfo *)>(origNetworkKick)(self, player, info, method);
}

void hk_NetworkBan(void *self, int32_t id, void *info, const MethodInfo *method) {
    if (enabled(FEAT_ANTIBAN) || enabled(FEAT_ANTIKICK)) {
        return;
    }
    originalAs<void (*)(void *, int32_t, void *, const MethodInfo *)>(origNetworkBan)(self, id, info, method);
}

bool hk_NetworkClose(void *player, const MethodInfo *method) {
    if (enabled(FEAT_ANTIKICK)) {
        return false;
    }
    return originalAs<bool (*)(void *, const MethodInfo *)>(origNetworkClose)(player, method);
}

Vec3 hk_CalcShotPoint(void *self, Vec3 origin, Vec3 direction, float distance, const MethodInfo *method) {
    Vec3 original = originalAs<Vec3 (*)(void *, Vec3, Vec3, float, const MethodInfo *)>(origCalcShotPoint)(self, origin, direction, distance, method);
    if (!alive(self) || !isLocalPlayer(self)) {
        return original;
    }
    if (enabled(FEAT_ESP_BULLET_TRACE)) {
        pushBulletTracer(origin, direction, original);
    }
    return enabled(FEAT_AIMBOT) || enabled(FEAT_SILENT_AIM) ? chooseAimPoint(origin, direction) : original;
}

void hk_BulletDamage(void *self, void *damage, const MethodInfo *method) {
    if (enabled(FEAT_DAMAGE_MULT)) {
        float multiplier = floatState(FEAT_DAMAGE_MULT);
        setFloat(damage, offBulletDist, 9999.0f);
        setFloat(damage, offBulletFatal, 9999.0f);
        setFloat(damage, offBulletFalloff, 9999.0f);
        setFloat(damage, offBulletCanDamage, 9999.0f);
        (void)multiplier;
    }
    originalAs<void (*)(void *, void *, const MethodInfo *)>(origBulletDamage)(self, damage, method);
}

bool hk_BulletRaycast(void *self, Ray ray, void *hit, float distance, int32_t layer, const MethodInfo *method) {
    if (enabled(FEAT_WALLBANG)) {
        distance = 9999.0f;
        layer = -1;
    }
    return originalAs<bool (*)(void *, Ray, void *, float, int32_t, const MethodInfo *)>(origBulletRaycast)(self, ray, hit, distance, layer, method);
}

void hk_FPSRecoil(void *self, float amount, const MethodInfo *method) {
    if (!enabled(FEAT_NO_RECOIL)) {
        originalAs<void (*)(void *, float, const MethodInfo *)>(origFPSRecoil)(self, amount, method);
    }
}

void hk_FPSCalcRecoil(void *self, const MethodInfo *method) {
    if (!enabled(FEAT_NO_RECOIL)) {
        originalAs<void (*)(void *, const MethodInfo *)>(origFPSCalcRecoil)(self, method);
    }
}

void hk_RecoilMotionTick(void *self, float delta, const MethodInfo *method) {
    if (!enabled(FEAT_NO_RECOIL)) {
        originalAs<void (*)(void *, float, const MethodInfo *)>(origRecoilMotionTick)(self, delta, method);
    }
}

void hk_PSCalcRecoilCam(void *self, const MethodInfo *method) {
    if (!enabled(FEAT_NO_RECOIL)) {
        originalAs<void (*)(void *, const MethodInfo *)>(origPSCalcRecoilCam)(self, method);
    }
}

void hk_PSSetRecoilAccuracy(void *self, const MethodInfo *method) {
    if (!enabled(FEAT_NO_RECOIL)) {
        originalAs<void (*)(void *, const MethodInfo *)>(origPSSetRecoilAccuracy)(self, method);
    }
}

float hk_PSAccuracy(void *self, const MethodInfo *method) {
    if (enabled(FEAT_NO_SPREAD) && alive(self) && isLocalPlayer(self)) {
        return 0.0f;
    }
    return originalAs<float (*)(void *, const MethodInfo *)>(origPSAccuracy)(self, method);
}

void hk_SmoothShake(void *self, float a, float b, float c, int32_t d, const MethodInfo *method) {
    if (!enabled(FEAT_NO_SHAKE)) {
        originalAs<void (*)(void *, float, float, float, int32_t, const MethodInfo *)>(origSmoothShake)(self, a, b, c, d, method);
    }
}

void hk_SwayTick(void *self, float a, float b, const MethodInfo *method) {
    if (!enabled(FEAT_NO_SHAKE)) {
        originalAs<void (*)(void *, float, float, const MethodInfo *)>(origSwayTick)(self, a, b, method);
    }
}

float hk_WeaponDeltaShot(void *self, int32_t index, const MethodInfo *method) {
    if (enabled(FEAT_NO_SPREAD)) {
        return 0.0f;
    }
    return originalAs<float (*)(void *, int32_t, const MethodInfo *)>(origWeaponDeltaShot)(self, index, method);
}

float hk_PSDamageMul(void *self, const MethodInfo *method) {
    float original = originalAs<float (*)(void *, const MethodInfo *)>(origPSDamageMul)(self, method);
    if (enabled(FEAT_DAMAGE_MULT) && alive(self) && isLocalPlayer(self)) {
        return original * floatState(FEAT_DAMAGE_MULT);
    }
    return original;
}

float hk_PSReloadMul(void *self, const MethodInfo *method) {
    float original = originalAs<float (*)(void *, const MethodInfo *)>(origPSReloadMul)(self, method);
    if (enabled(FEAT_FAST_RELOAD) && alive(self) && isLocalPlayer(self)) {
        return original * 0.05f;
    }
    return original;
}

bool hk_PSNeedAmmo(void *self, const MethodInfo *method) {
    if (enabled(FEAT_INF_AMMO) && alive(self) && isLocalPlayer(self)) {
        return false;
    }
    return originalAs<bool (*)(void *, const MethodInfo *)>(origPSNeedAmmo)(self, method);
}

void hk_WeaponEmptyClip(void *self, const MethodInfo *method) {
    if (!enabled(FEAT_INF_AMMO)) {
        originalAs<void (*)(void *, const MethodInfo *)>(origWeaponEmptyClip)(self, method);
    }
}

void hk_ShotgunTrace(void *self, const MethodInfo *method) {
    if (enabled(FEAT_SHOTGUN_PELLETS)) {
        setInt(self, offShotgunRounds, intState(FEAT_SHOTGUN_PELLETS));
    }
    originalAs<void (*)(void *, const MethodInfo *)>(origShotgunTrace)(self, method);
}

void hk_BurstWeaponShot(void *self, int32_t a, int32_t b, int32_t c, const MethodInfo *method) {
    if (enabled(FEAT_BURST_SHOTS)) {
        setInt(self, offBurstShots, intState(FEAT_BURST_SHOTS));
        setFloat(self, offBurstDelta, 0.01f);
    }
    originalAs<void (*)(void *, int32_t, int32_t, int32_t, const MethodInfo *)>(origBurstWeaponShot)(self, a, b, c, method);
}

bool hk_WeaponCanShoot(void *self, const MethodInfo *method) {
    if (enabled(FEAT_ALWAYS_SHOOT) && alive(self)) {
        return true;
    }
    return originalAs<bool (*)(void *, const MethodInfo *)>(origWeaponCanShoot)(self, method);
}

bool hk_WeaponValidAnim(void *self, const MethodInfo *method) {
    if (enabled(FEAT_ALWAYS_SHOOT) && alive(self)) {
        return true;
    }
    return originalAs<bool (*)(void *, const MethodInfo *)>(origWeaponValidAnim)(self, method);
}

void hk_GrenadeStart(void *self, const MethodInfo *method) {
    originalAs<void (*)(void *, const MethodInfo *)>(origGrenadeStart)(self, method);
    if (enabled(FEAT_GRENADE_MOD)) {
        setBool(self, offGrenadeGuided, true);
        setFloat(self, offGrenadeSens, 25.0f);
        setFloat(self, offGrenadeDist, 100.0f);
        setFloat(self, offGrenadeAngle, 180.0f);
        setBool(self, offGrenadeCollision, true);
        setFloat(self, offGrenadeCollisionTime, 0.0f);
        setFloat(self, offGrenadeRadius, 25.0f);
    }
}

void hk_Explosion(void *self, const MethodInfo *method) {
    if (enabled(FEAT_GRENADE_MOD)) {
        setFloat(self, offExplosionRadius, 25.0f);
    }
    originalAs<void (*)(void *, const MethodInfo *)>(origExplosion)(self, method);
}

void hk_PSRealDamage(void *self, void *killer, int16_t weapon, int16_t damage, Vec3 first, Vec3 direction, void *info, const MethodInfo *method) {
    if (enabled(FEAT_GODMODE) && alive(self) && isLocalPlayer(self)) {
        return;
    }
    if (enabled(FEAT_NO_FALL) && alive(self) && isLocalPlayer(self) && killer == nullptr) {
        return;
    }
    originalAs<void (*)(void *, void *, int16_t, int16_t, Vec3, Vec3, void *, const MethodInfo *)>(origPSRealDamage)(self, killer, weapon, damage, first, direction, info, method);
}

void hk_PSApplyFlash(void *self, Vec3 position, const MethodInfo *method) {
    if (!enabled(FEAT_ANTI_FLASH)) {
        originalAs<void (*)(void *, Vec3, const MethodInfo *)>(origPSApplyFlash)(self, position, method);
    }
}

void hk_PSDrawFlash(void *self, const MethodInfo *method) {
    if (!enabled(FEAT_ANTI_FLASH)) {
        originalAs<void (*)(void *, const MethodInfo *)>(origPSDrawFlash)(self, method);
    }
}

void hk_PSFreeze(void *self, float time, void *info, const MethodInfo *method) {
    if (!enabled(FEAT_ANTI_FREEZE_SLOW)) {
        originalAs<void (*)(void *, float, void *, const MethodInfo *)>(origPSFreeze)(self, time, info, method);
    }
}

void hk_PSSetSpeed(void *self, bool slow, float multiplier, float time, int32_t sprint, const MethodInfo *method) {
    if (enabled(FEAT_ANTI_FREEZE_SLOW) && slow) {
        return;
    }
    if (enabled(FEAT_SPEED_MULT) && alive(self) && isLocalPlayer(self)) {
        multiplier *= floatState(FEAT_SPEED_MULT);
    }
    if (enabled(FEAT_JUMP_MULT) && alive(self) && isLocalPlayer(self)) {
        multiplier *= floatState(FEAT_JUMP_MULT);
    }
    originalAs<void (*)(void *, bool, float, float, int32_t, const MethodInfo *)>(origPSSetSpeed)(self, slow, multiplier, time, sprint, method);
}

float hk_PSRunSpeed(void *self, const MethodInfo *method) {
    float original = originalAs<float (*)(void *, const MethodInfo *)>(origPSRunSpeed)(self, method);
    if (alive(self) && isLocalPlayer(self)) {
        if (enabled(FEAT_SPEED_MULT)) {
            original *= floatState(FEAT_SPEED_MULT);
        }
        if (enabled(FEAT_JUMP_MULT)) {
            original *= floatState(FEAT_JUMP_MULT);
        }
    }
    return original;
}

bool hk_PSHasPerk(void *self, void *perk, const MethodInfo *method) {
    if (enabled(FEAT_ALL_PERKS) && alive(self) && isLocalPlayer(self)) {
        return true;
    }
    return originalAs<bool (*)(void *, void *, const MethodInfo *)>(origPSHasPerk)(self, perk, method);
}

float hk_PSStamina(void *self, const MethodInfo *method) {
    float original = originalAs<float (*)(void *, const MethodInfo *)>(origPSStamina)(self, method);
    return enabled(FEAT_INF_STAMINA) && alive(self) && isLocalPlayer(self) ? 100.0f : original;
}

bool hk_PSGrounded(void *self, const MethodInfo *method) {
    if (enabled(FEAT_AIR_JUMP) && alive(self) && isLocalPlayer(self)) {
        return true;
    }
    return originalAs<bool (*)(void *, const MethodInfo *)>(origPSGrounded)(self, method);
}

float hk_BombReload(void *self, const MethodInfo *method) {
    if (enabled(FEAT_INSTANT_BOMB)) {
        return 0.0f;
    }
    return originalAs<float (*)(void *, const MethodInfo *)>(origBombReload)(self, method);
}

void hk_HoldUpdate(void *self, const MethodInfo *method) {
    if (enabled(FEAT_INSTANT_BOMB)) {
        setFloat(self, offHoldTime, 0.05f);
    }
    originalAs<void (*)(void *, const MethodInfo *)>(origHoldUpdate)(self, method);
}

void hk_TerminalUpdate(void *self, const MethodInfo *method) {
    if (enabled(FEAT_INSTANT_BOMB)) {
        setFloat(self, offTerminalMin, 0.05f);
        setFloat(self, offTerminalMax, 0.05f);
    }
    originalAs<void (*)(void *, const MethodInfo *)>(origTerminalUpdate)(self, method);
}

void hk_HoldPointUpdate(void *self, const MethodInfo *method) {
    if (enabled(FEAT_INSTANT_BOMB)) {
        setFloat(self, offHoldPointTime, 0.05f);
        setFloat(self, offHoldPointDelay, 0.0f);
    }
    originalAs<void (*)(void *, const MethodInfo *)>(origHoldPointUpdate)(self, method);
}

void hk_OHUpdate(void *self, const MethodInfo *method) {
    originalAs<void (*)(void *, const MethodInfo *)>(origOHUpdate)(self, method);
    applyTick();
    handleActions();
    refreshEsp();
}

bool hk_GameTypeNames(const MethodInfo *method) {
    if (enabled(FEAT_WALL_NAMES)) {
        return true;
    }
    return originalAs<bool (*)(const MethodInfo *)>(origGameTypeNames)(method);
}

bool hk_PawnShowName(void *pawn, const MethodInfo *method) {
    if (enabled(FEAT_WALL_NAMES)) {
        return true;
    }
    return originalAs<bool (*)(void *, const MethodInfo *)>(origPawnShowName)(pawn, method);
}

bool hk_GameTypeRadar(void *self, const MethodInfo *method) {
    if (enabled(FEAT_RADAR_ALL)) {
        return true;
    }
    return originalAs<bool (*)(void *, const MethodInfo *)>(origGameTypeRadar)(self, method);
}

void hk_PawnSetVisible(void *pawn, bool visible, const MethodInfo *method) {
    if (enabled(FEAT_REVEAL_HIDDEN)) {
        visible = true;
    }
    originalAs<void (*)(void *, bool, const MethodInfo *)>(origPawnSetVisible)(pawn, visible, method);
}

void hk_DreadSmoke(void *self, bool enabledSmoke, const MethodInfo *method) {
    if (enabled(FEAT_REVEAL_HIDDEN)) {
        enabledSmoke = false;
    }
    originalAs<void (*)(void *, bool, const MethodInfo *)>(origDreadSmoke)(self, enabledSmoke, method);
}

void hk_TrapUpdate(void *self, const MethodInfo *method) {
    if (enabled(FEAT_REVEAL_HIDDEN)) {
        setFloat(self, offTrapStart, 999.0f);
        setFloat(self, offTrapFull, 999.0f);
    }
    originalAs<void (*)(void *, const MethodInfo *)>(origTrapUpdate)(self, method);
}

void hk_FogUpdate(void *self, const MethodInfo *method) {
    if (enabled(FEAT_NO_FOG)) {
        if (mCompTransform.valid()) {
            const MethodInfo *info = Il2CppGetMethodInfo(kGameImage, "", "PlayerScript", "set_fogMode", 1);
            void *setter = Il2CppGetMethodOffset(kGameImage, "", "PlayerScript", "set_fogMode", 1);
            if (setter != nullptr && info != nullptr) {
                reinterpret_cast<void (*)(void *, int, const MethodInfo *)>(setter)(self, 0, info);
            }
        }
        return;
    }
    originalAs<void (*)(void *, const MethodInfo *)>(origFogUpdate)(self, method);
}

void hk_FPSAnimateFov(void *self, const MethodInfo *method) {
    originalAs<void (*)(void *, const MethodInfo *)>(origFPSAnimateFov)(self, method);
    if (enabled(FEAT_FOV_VAL) && floatState(FEAT_FOV_VAL) > 0.0f) {
        setFloat(self, offFPSFov, floatState(FEAT_FOV_VAL));
    }
}

bool hk_BotFire(void *self, void *target, const MethodInfo *method) {
    if (enabled(FEAT_PVE_PACIFY)) {
        return false;
    }
    return originalAs<bool (*)(void *, void *, const MethodInfo *)>(origBotFire)(self, target, method);
}

bool hk_EnemyFire(void *self, void *target, const MethodInfo *method) {
    if (enabled(FEAT_PVE_PACIFY)) {
        return false;
    }
    return originalAs<bool (*)(void *, void *, const MethodInfo *)>(origEnemyFire)(self, target, method);
}

void hk_MonsterCreateHit(void *self, const MethodInfo *method) {
    if (!enabled(FEAT_PVE_PACIFY)) {
        originalAs<void (*)(void *, const MethodInfo *)>(origMonsterCreateHit)(self, method);
    }
}

void hk_MonsterInit(void *self, const MethodInfo *method) {
    originalAs<void (*)(void *, const MethodInfo *)>(origMonsterInit)(self, method);
    if (enabled(FEAT_PVE_ONEHIT)) {
        setInt(self, offMonsterHealth, 1);
    }
}

void hk_EnemyRespawn(void *self, const MethodInfo *method) {
    originalAs<void (*)(void *, const MethodInfo *)>(origEnemyRespawn)(self, method);
    if (enabled(FEAT_PVE_ONEHIT)) {
        setInt(self, offEnemyHealth, 1);
    }
}

void hk_LabAddSecret(void *self, int32_t amount, const MethodInfo *method) {
    if (enabled(FEAT_LAB_SAFE_LIMIT) && sane(self)) {
        void *config = validOffset(offLabConfig) ? *reinterpret_cast<void **>(reinterpret_cast<uintptr_t>(self) + offLabConfig) : nullptr;
        if (sane(config)) {
            const MethodInfo *info = Il2CppGetMethodInfo(kGameImage, "", "LaboratoryConfigObj", "GetMaxSecretFromDay", 0);
            void *getter = Il2CppGetMethodOffset(kGameImage, "", "LaboratoryConfigObj", "GetMaxSecretFromDay", 0);
            int maxSecret = getter != nullptr && info != nullptr ? reinterpret_cast<int (*)(void *, const MethodInfo *)>(getter)(config, info) : 0;
            if (validOffset(offLabSecret)) {
                int current = *reinterpret_cast<int *>(reinterpret_cast<uintptr_t>(self) + offLabSecret);
                amount = maxSecret > current ? maxSecret - current : 0;
            }
        }
    }
    originalAs<void (*)(void *, int32_t, const MethodInfo *)>(origLabAddSecret)(self, amount, method);
}

void hk_InterstitialShow(void *self, int32_t placement, const MethodInfo *method) {
    if (!enabled(FEAT_NO_ADS)) {
        originalAs<void (*)(void *, int32_t, const MethodInfo *)>(origInterstitialShow)(self, placement, method);
    }
}

bool hk_XAdsIsTime(const MethodInfo *method) {
    if (enabled(FEAT_NO_ADS)) {
        return false;
    }
    return originalAs<bool (*)(const MethodInfo *)>(origXAdsIsTime)(method);
}

void hk_MaxShowInter(void *a, void *b, void *c, const MethodInfo *method) {
    if (!enabled(FEAT_NO_ADS)) {
        originalAs<void (*)(void *, void *, void *, const MethodInfo *)>(origMaxShowInter)(a, b, c, method);
    }
}

void hk_MaxShowAppOpen(void *a, void *b, void *c, const MethodInfo *method) {
    if (!enabled(FEAT_NO_ADS)) {
        originalAs<void (*)(void *, void *, void *, const MethodInfo *)>(origMaxShowAppOpen)(a, b, c, method);
    }
}

void hk_MaxShowBanner(void *ad, const MethodInfo *method) {
    if (!enabled(FEAT_NO_ADS)) {
        originalAs<void (*)(void *, const MethodInfo *)>(origMaxShowBanner)(ad, method);
    }
}

bool hk_RewardReady(void *self, const MethodInfo *method) {
    if (enabled(FEAT_INSTANT_REWARDED)) {
        return true;
    }
    return originalAs<bool (*)(void *, const MethodInfo *)>(origRewardIsReady)(self, method);
}

bool hk_MaxRewardReady(void *unitId, const MethodInfo *method) {
    if (enabled(FEAT_INSTANT_REWARDED)) {
        return true;
    }
    return originalAs<bool (*)(void *, const MethodInfo *)>(origMaxRewardReady)(unitId, method);
}

void hk_RewardShow(void *self, int32_t a, int32_t b, const MethodInfo *method) {
    originalAs<void (*)(void *, int32_t, int32_t, const MethodInfo *)>(origRewardShow)(self, a, b, method);
}

float hk_GPSAdsDelay(void *self, void *key, const MethodInfo *method) {
    if (enabled(FEAT_INSTANT_REWARDED)) {
        return 0.0f;
    }
    return originalAs<float (*)(void *, void *, const MethodInfo *)>(origGPSAdsDelay)(self, key, method);
}

float hk_RewardBoxDelay(void *self, const MethodInfo *method) {
    if (enabled(FEAT_INSTANT_REWARDED)) {
        return 0.0f;
    }
    return originalAs<float (*)(void *, const MethodInfo *)>(origRewardBoxDelay)(self, method);
}

bool hk_InventoryWeapon(void *self, void *weapon, const MethodInfo *method) {
    if (enabled(FEAT_UNLOCK_ALL)) {
        return true;
    }
    return originalAs<bool (*)(void *, void *, const MethodInfo *)>(origInventoryWeapon)(self, weapon, method);
}

bool hk_InventorySkin(void *self, void *skin, const MethodInfo *method) {
    if (enabled(FEAT_UNLOCK_ALL)) {
        return true;
    }
    return originalAs<bool (*)(void *, void *, const MethodInfo *)>(origInventorySkin)(self, skin, method);
}

bool hk_InventoryCanUse(void *self, void *item, int32_t count, const MethodInfo *method) {
    if (enabled(FEAT_UNLOCK_ALL)) {
        return true;
    }
    return originalAs<bool (*)(void *, void *, int32_t, const MethodInfo *)>(origInventoryCanUse)(self, item, count, method);
}

bool hk_WeaponNeedUnlock(void *weapon, const MethodInfo *method) {
    if (enabled(FEAT_UNLOCK_ALL)) {
        return false;
    }
    return originalAs<bool (*)(void *, const MethodInfo *)>(origWeaponNeedUnlock)(weapon, method);
}

bool hk_WeaponNeedCareer(void *weapon, const MethodInfo *method) {
    if (enabled(FEAT_UNLOCK_ALL)) {
        return false;
    }
    return originalAs<bool (*)(void *, const MethodInfo *)>(origWeaponNeedCareer)(weapon, method);
}

bool hk_WeaponUpgradeLocked(void *weapon, const MethodInfo *method) {
    if (enabled(FEAT_UNLOCK_ALL)) {
        return false;
    }
    return originalAs<bool (*)(void *, const MethodInfo *)>(origWeaponUpgradeLocked)(weapon, method);
}

bool hk_SkinHasItem(void *self, const MethodInfo *method) {
    if (enabled(FEAT_UNLOCK_ALL)) {
        return true;
    }
    return originalAs<bool (*)(void *, const MethodInfo *)>(origSkinHasItem)(self, method);
}

bool hk_ProfileHasItem(void *self, const MethodInfo *method) {
    if (enabled(FEAT_UNLOCK_ALL)) {
        return true;
    }
    return originalAs<bool (*)(void *, const MethodInfo *)>(origProfileHasItem)(self, method);
}

bool hk_AvatarCanUse(void *self, const MethodInfo *method) {
    if (enabled(FEAT_UNLOCK_ALL)) {
        return true;
    }
    return originalAs<bool (*)(void *, const MethodInfo *)>(origAvatarCanUse)(self, method);
}

bool hk_PSSkinValid(void *self, void *skin, const MethodInfo *method) {
    if (enabled(FEAT_UNLOCK_ALL)) {
        return true;
    }
    return originalAs<bool (*)(void *, void *, const MethodInfo *)>(origPSSkinValid)(self, skin, method);
}

void *hk_ShopMoney(void *self, const MethodInfo *method) {
    void *money = originalAs<void *(*)(void *, const MethodInfo *)>(origShopMoney)(self, method);
    if (enabled(FEAT_FREE_BOMB_SHOP) && offPCFullShotDelay != 0 && self != nullptr) {
        *reinterpret_cast<int32_t *>(reinterpret_cast<uintptr_t>(self) + offPCFullShotDelay) = 999999;
    }
    return money;
}

void hk_ShopRecalc(void *self, void *shop, const MethodInfo *method) {
    originalAs<void (*)(void *, void *, const MethodInfo *)>(origShopRecalc)(self, shop, method);
}

bool hk_GPSVip(void *self, const MethodInfo *method) {
    if (enabled(FEAT_LOCAL_VIP)) {
        return true;
    }
    return originalAs<bool (*)(void *, const MethodInfo *)>(origGPSVip)(self, method);
}

void resolveAndInstall() {
    Il2CppAttach();
    for (int attempt = 0; attempt < 300 && !gInstalled.load(); ++attempt) {
        if (!Il2CppIsAssembliesLoaded()) {
            sleep(1);
            continue;
        }
        mKubeBan = resolve(kGameImage, "kube", "Kube", "Ban", 1);
        mOHBanned = resolve(kGameImage, "", "ObjectsHolderScript", "Banned", 1);
        mGPSBanPlayer = resolve(kGameImage, "", "GameParamsScript", "BanPlayer", 1);
        mGPSDetectCopy = resolve(kGameImage, "", "GameParamsScript", "DetectCopy", 0);
        mBCSInvSpeed = resolve(kGameImage, "", "BattleControllerScript", "invSpeedHack", 0);
        mDuelACDie = resolve(kGameImage, "", "DuelController", "AnticheatShouldDie", 1);
        mPSDuelKill = resolve(kGameImage, "", "PlayerScript", "DuelExtrnalKillHack", 1);
        mPSValidKiller = resolve(kGameImage, "", "PlayerScript", "IsValidKillerAndWeapon", 2);
        mPSCheckDamage = resolve(kGameImage, "", "PlayerScript", "CheckValidDamageVector", 4);
        mPSValidPVE = resolve(kGameImage, "", "PlayerScript", "ValidatePVEDamage", 2);
        mBCSValidItemDamage = resolve(kGameImage, "", "BattleControllerScript", "ValidateItemDamage", 5);
        mInventoryOk = resolve(kGameImage, "", "InventoryScript", "get_isOk", 0);
        mRewardOk = resolve(kGameImage, "", "RevarderVideoConfig", "get_isOk", 0);
        mACMonSlow = resolve(kGameImage, "", "ACMON", "SlowUpdate", 0);
        mACMonMy = resolve(kGameImage, "", "ACMON", "MyUpdate", 0);
        mACMonStatic = resolve(kGameImage, "", "ACMON", "StaticUpdate", 0);
        mObscuredStart = resolve(kGameImage, kDetectorNamespace, "ObscuredCheatingDetector", "StartDetectionInternal", 1);
        mObscuredDetected = resolve(kGameImage, kDetectorNamespace, "ObscuredCheatingDetector", "OnCheatingDetected", 0);
        mSpeedDetectorStart = resolve(kGameImage, kDetectorNamespace, "SpeedHackDetector", "StartDetectionInternal", 4);
        mWallDetectorStart = resolve(kGameImage, kDetectorNamespace, "WallHackDetector", "StartDetectionInternal", 2);
        mWallDetectorDetect = resolve(kGameImage, kDetectorNamespace, "WallHackDetector", "Detect", 0);
        mInjectionStart = resolve(kGameImage, kDetectorNamespace, "InjectionDetector", "StartDetectionInternal", 1);
        mInjectionDetected = resolve(kGameImage, kDetectorNamespace, "InjectionDetector", "OnInjectionDetected", 0);
        mBarkDogEat = resolve(kGameImage, "com.nbsh", "BarkDog", "Eat", 0);
        mZEvalExec = resolve(kGameImage, "", "ZEvalEngine", "Exec", 2);
        mNetworkKick = resolve(kGameImage, "", "NetworkObject", "_KickPlayer", 2);
        mNetworkBan = resolve(kGameImage, "", "NetworkObject", "_BanPlayer", 2);
        mNetworkClose = resolve(kGameImage, "", "MunityNetwork", "CloseConnection", 1);
        mCalcShotPoint = resolve(kGameImage, "", "PlayerScript", "calcShotPoint", 3);
        mBulletDamage = resolve(kGameImage, "", "BulletScript", "SetDamageParam", 1);
        mBulletRaycast = resolve(kGameImage, "", "BulletScript", "Raycast", 4);
        mFPSRecoil = resolve(kGameImage, "", "FPSCamera", "Recoil", 1);
        mFPSCalcRecoil = resolve(kGameImage, "", "FPSCamera", "CalculateRecoil", 0);
        mRecoilMotionTick = resolve(kGameImage, "", "RecoilMotion", "Tick", 1);
        mPSCalcRecoilCam = resolve(kGameImage, "", "PlayerScript", "CalculateRecoilForCamera", 0);
        mPSSetRecoilAccuracy = resolve(kGameImage, "", "PlayerScript", "SetRecoilAndAccuracy", 0);
        mPSAccuracy = resolve(kGameImage, "", "PlayerScript", "get_CurrentAccuracy", 0);
        mSmoothShake = resolve(kGameImage, "", "SmoothFollow", "ShakeCamera", 4);
        mSwayTick = resolve(kGameImage, "", "SwayMotion", "Tick", 2);
        mWeaponDeltaShot = resolve(kGameImage, "", "WeaponParamsObj", "DeltaShotArrayMod", 1);
        mPSDamageMul = resolve(kGameImage, "", "PlayerScript", "get_getDamageMul", 0);
        mPSReloadMul = resolve(kGameImage, "", "PlayerScript", "get_getReloadMul", 0);
        mPSNeedAmmo = resolve(kGameImage, "", "PlayerScript", "NeedAmmo", 0);
        mWeaponEmptyClip = resolve(kGameImage, "", "WeaponScript", "WeaponEmptyClip", 0);
        mShotgunTrace = resolve(kGameImage, "", "ShotgunBulletScript", "DoTraceDamage", 0);
        mBurstWeaponShot = resolve(kGameImage, "", "BurstWeaponScript", "WeaponShot", 3);
        mWeaponCanShoot = resolve(kGameImage, "", "WeaponScript", "canShoot", 0);
        mWeaponValidAnim = resolve(kGameImage, "", "WeaponScript", "IsValidAnimationForShooting", 0);
        mGrenadeStart = resolve(kGameImage, "", "NetGrenadeScript", "InternalStart", 0);
        mExplosion = resolve(kGameImage, "", "ExplosionScript", "DoExplosion", 0);
        mPSRealDamage = resolve(kGameImage, "", "PlayerScript", "_RealApplyDamage", 6);
        mPSApplyFlash = resolve(kGameImage, "", "PlayerScript", "ApplyFlash", 1);
        mPSDrawFlash = resolve(kGameImage, "", "PlayerScript", "DrawFlash", 0);
        mPSFreeze = resolve(kGameImage, "", "PlayerScript", "_Freeze", 2);
        mPSSetSpeed = resolve(kGameImage, "", "PlayerScript", "SetSpeed", 4);
        mPSRunSpeed = resolve(kGameImage, "", "PlayerScript", "get_realRunSpeed", 0);
        mPSHasPerk = resolve(kGameImage, "", "PlayerScript", "HasPerk", 1);
        mPSStamina = resolve(kGameImage, "", "PlayerScript", "get_stamina", 0);
        mPSGrounded = resolve(kGameImage, "", "PlayerScript", "get__groundedByTime", 0);
        mBombReload = resolve(kGameImage, "", "BombScript", "get_reloadTime", 0);
        mHoldUpdate = resolve(kGameImage, "", "ItemActivateByHold", "Update", 0);
        mTerminalUpdate = resolve(kGameImage, "", "TerminalScript", "Update", 0);
        mHoldPointUpdate = resolve(kGameImage, "", "HoldPointScript", "Update", 0);
        mOHTargets = resolve(kGameImage, "", "ObjectsHolderScript", "GetPawnTargets", 0);
        mOHUpdate = resolve(kGameImage, "", "ObjectsHolderScript", "Update", 0);
        mGameTypeNames = resolve(kGameImage, "", "GameTypeControllerBase", "get_alwaysShowNames", 0);
        mPawnShowName = resolve(kGameImage, "kube", "Pawn", "ShowUiName", 0);
        mGameTypeRadar = resolve(kGameImage, "", "GameTypeControllerBase", "get_showMiniMap", 0);
        mPawnSetVisible = resolve(kGameImage, "kube", "Pawn", "SetVisible", 1);
        mDreadSmoke = resolve(kGameImage, "", "DreadspawnScript", "SwitchSmoke", 1);
        mTrapUpdate = resolve(kGameImage, "", "TrapVisibility", "Update", 0);
        mFogUpdate = resolve(kGameImage, "", "PlayerScript", "FogUpdate", 0);
        mFPSAnimateFov = resolve(kGameImage, "", "FPSCamera", "AnimateFOV", 0);
        mBotFire = resolve(kGameImage, "", "BotScript", "FireToTarget", 1);
        mEnemyFire = resolve(kGameImage, "", "EnemyScript", "FireToTarget", 1);
        mMonsterCreateHit = resolve(kGameImage, "", "MonsterScript", "CreateHit", 0);
        mMonsterInit = resolve(kGameImage, "", "MonsterScript", "Init", 0);
        mEnemyRespawn = resolve(kGameImage, "", "EnemyScript", "InternalRespawn", 0);
        mLabAddSecret = resolve(kGameImage, "", "Laboratory", "AddSecretResources", 1);
        mInterstitialShow = resolve(kGameImage, "", "InterstitialsADS", "ShowInter", 1);
        mXAdsIsTime = resolve(kGameImage, "", "XADS", "IsTime", 0);
        mMaxShowInter = resolve(kGameImage, "", "MaxSdkAndroid", "ShowInterstitial", 3);
        mMaxShowAppOpen = resolve(kGameImage, "", "MaxSdkAndroid", "ShowAppOpenAd", 3);
        mMaxShowBanner = resolve(kGameImage, "", "MaxSdkAndroid", "ShowBanner", 1);
        mRewardIsReady = resolve(kGameImage, "", "RewardedADS", "IsReady", 0);
        mMaxRewardReady = resolve(kGameImage, "", "MaxSdkAndroid", "IsRewardedAdReady", 1);
        mRewardShow = resolve(kGameImage, "", "RewardedADS", "ShowRewarded", 2);
        mGPSAdsDelay = resolve(kGameImage, "", "GameParamsScript", "GetAdsDelayByKey", 1);
        mRewardBoxDelay = resolve(kGameImage, "", "RewardedBoxesDialog", "get__adsDelay", 0);
        mInventoryWeapon = resolve(kGameImage, "", "InventoryScript", "IsWeaponAvailable", 1);
        mInventorySkin = resolve(kGameImage, "", "InventoryScript", "IsWeaponHasSkin", 1);
        mInventoryCanUse = resolve(kGameImage, "", "InventoryScript", "CanUseSpecificItem", 2);
        mWeaponNeedUnlock = resolve(kGameImage, "kube.data", "WeaponRang", "needUnlock", 1);
        mWeaponNeedCareer = resolve(kGameImage, "kube.data", "WeaponRang", "needCareer", 1);
        mWeaponUpgradeLocked = resolve(kGameImage, "kube.data", "WeaponRang", "upgradeLocked", 1);
        mSkinHasItem = resolve(kGameImage, "", "SkinDescObj", "get_hasItem", 0);
        mProfileHasItem = resolve(kGameImage, "", "ProfileItemDescObj", "get_hasItem", 0);
        mAvatarCanUse = resolve(kGameImage, "", "AvatarItem", "get_canUse", 0);
        mPSSkinValid = resolve(kGameImage, "", "PlayerScript", "IsWeaponSkinValid", 1);
        mShopMoney = resolve(kGameImage, "", "BattleControllerScript", "get_ShopMoney", 0);
        mShopRecalc = resolve(kGameImage, "", "WeaponShopMenu", "RecalculatePrice", 1);
        mGPSVip = resolve(kGameImage, "", "GameParamsScript", "get_isVIP", 0);
        mGUIExecute = resolve(kGameImage, "", "GUIConsole", "Execute", 1);
        mConsoleExecute = resolve(kGameImage, "", "ZEvalEngine", "Exec", 2);
        mSimEnable = resolve(kGameImage, kPhotonNamespace, "NetworkSimulationSet", "set_IsSimulationEnabled", 1);
        mSimLag = resolve(kGameImage, kPhotonNamespace, "NetworkSimulationSet", "set_OutgoingLag", 1);
        mSimLoss = resolve(kGameImage, kPhotonNamespace, "NetworkSimulationSet", "set_OutgoingLossPercentage", 1);
        mMunGetPeer = resolve(kGameImage, "", "MunityNetwork", "get_networkingPeer", 0);
        mPeerGetSettings = resolve(kGameImage, kPhotonNamespace, "NetworkingPeerBase", "get_NetworkSimulationSettings", 0);
        mNetRestart = resolve(kGameImage, "", "NetworkObject", "RoundRestart", 1);
        mNetScore = resolve(kGameImage, "", "NetworkObject", "ChangeTeamScore", 2);
        mNetSpawn = resolve(kGameImage, "", "NetworkObject", "SpawnMonster", 2);
        mBCSPlayer = resolve(kGameImage, "", "PlayerConfig", "get_playerConfig", 0);
        mBCSCamera = resolve(kGameImage, "", "BattleControllerScript", "GetCamera", 0);
        mPawnTeam = resolve(kGameImage, "kube", "Pawn", "getTeam", 0);
        mPawnHealth = resolve(kGameImage, "kube", "Pawn", "GetHealth", 0);
        mPSLocal = resolve(kGameImage, "", "PlayerScript", "get_islocal", 0);
        mPSName = resolve(kGameImage, "", "PlayerScript", "get_playerName", 0);
        mCompTransform = resolve(kCoreImage, "UnityEngine", "Component", "get_transform", 0);
        mTransformPosition = resolve(kCoreImage, "UnityEngine", "Transform", "get_position", 0);
        mTransformUp = resolve(kCoreImage, "UnityEngine", "Transform", "get_up", 0);
        mTransformRight = resolve(kCoreImage, "UnityEngine", "Transform", "get_right", 0);
        mTransformForward = resolve(kCoreImage, "UnityEngine", "Transform", "get_forward", 0);
        mCameraProject = resolve(kCoreImage, "UnityEngine", "Camera", "WorldToScreenPoint", 1);
        mScreenWidth = resolve(kCoreImage, "UnityEngine", "Screen", "get_width", 0);
        mScreenHeight = resolve(kCoreImage, "UnityEngine", "Screen", "get_height", 0);
        mObscuredFloat = resolveTyped(kAcImage, "CodeStage.AntiCheat.ObscuredTypes", "ObscuredFloat", "op_Implicit", {"System.Single"});

        offBCSPlayer = fieldOffset(kGameImage, "", "BattleControllerScript", "ps");
        offBCSNetwork = fieldOffset(kGameImage, "", "BattleControllerScript", "NO");
        offPCAutoAim = fieldOffsetAny(kGameImage, "PlayerConfig", "autoaimAngle", offPCAutoAim);
        offPCAutoForce = fieldOffsetAny(kGameImage, "PlayerConfig", "autoaimForce", offPCAutoForce);
        offPCAutoHeli = fieldOffsetAny(kGameImage, "PlayerConfig", "autoaimAngleHelicopter", offPCAutoHeli);
        offPCSpread = fieldOffsetAny(kGameImage, "PlayerConfig", "spreadSize", offPCSpread);
        offPCAdditionalSpread = fieldOffsetAny(kGameImage, "PlayerConfig", "additionalSpread", offPCAdditionalSpread);
        offPCSniperSpread = fieldOffsetAny(kGameImage, "PlayerConfig", "sniperNoAimAccuracy", offPCSniperSpread);
        offPCJumpAccuracy = fieldOffsetAny(kGameImage, "PlayerConfig", "accuracyOnJump", offPCJumpAccuracy);
        offPCAutoFireDist = fieldOffsetAny(kGameImage, "PlayerConfig", "autoFireDist", offPCAutoFireDist);
        offPCAutoFireAimDist = fieldOffsetAny(kGameImage, "PlayerConfig", "autoFireDistAim", offPCAutoFireAimDist);
        offPCFullShotDelay = fieldOffsetAny(kGameImage, "PlayerConfig", "fullShotDelay", offPCFullShotDelay);
        offPCRegenDelta = fieldOffsetAny(kGameImage, "PlayerConfig", "regenerationDelta", offPCRegenDelta);
        offFPSFov = fieldOffset(kGameImage, "", "FPSCamera", "_fov");
        offTrapStart = fieldOffset(kGameImage, "", "TrapVisibility", "startDistance");
        offTrapFull = fieldOffset(kGameImage, "", "TrapVisibility", "fullVisibleDistance");
        offMonsterHealth = fieldOffset(kGameImage, "", "MonsterScript", "health");
        offEnemyHealth = fieldOffset(kGameImage, "", "EnemyScript", "_health");
        offLabConfig = fieldOffset(kGameImage, "", "Laboratory", "config");
        offLabSecret = fieldOffset(kGameImage, "", "Laboratory", "_tempSecret");
        offConsoleShow = Il2CppGetStaticFieldOffset(kGameImage, "", "GUIConsole", "show");
        if (offConsoleShow == static_cast<size_t>(-1) || offConsoleShow < 0x10000) {
            offConsoleShow = 0;
        }
        offBulletDist = fieldOffset(kGameImage, "", "BulletScript", "dist");
        offBulletFatal = fieldOffset(kGameImage, "", "BulletScript", "fatalDist");
        offBulletFalloff = fieldOffset(kGameImage, "", "BulletScript", "falloffEnd");
        offBulletCanDamage = fieldOffset(kGameImage, "", "BulletScript", "canDamageDist");
        offShotgunRounds = fieldOffset(kGameImage, "", "ShotgunBulletScript", "rounds");
        offBurstShots = fieldOffset(kGameImage, "", "BurstWeaponScript", "numShots");
        offBurstDelta = fieldOffset(kGameImage, "", "BurstWeaponScript", "deltaShot");
        offGrenadeGuided = fieldOffset(kGameImage, "", "NetGrenadeScript", "selfGuided");
        offGrenadeSens = fieldOffset(kGameImage, "", "NetGrenadeScript", "homingSens");
        offGrenadeDist = fieldOffset(kGameImage, "", "NetGrenadeScript", "maxDist");
        offGrenadeAngle = fieldOffset(kGameImage, "", "NetGrenadeScript", "maxAngle");
        offGrenadeCollision = fieldOffset(kGameImage, "", "NetGrenadeScript", "colAct");
        offGrenadeCollisionTime = fieldOffset(kGameImage, "", "NetGrenadeScript", "colTimeout");
        offGrenadeRadius = fieldOffset(kGameImage, "", "NetGrenadeScript", "expRadius");
        offExplosionRadius = fieldOffset(kGameImage, "", "ExplosionScript", "radius");
        offHoldTime = fieldOffset(kGameImage, "", "ItemActivateByHold", "holdTime");
        offTerminalMin = fieldOffset(kGameImage, "", "TerminalScript", "minHackTime");
        offTerminalMax = fieldOffset(kGameImage, "", "TerminalScript", "maxHackTime");
        offHoldPointTime = fieldOffset(kGameImage, "", "HoldPointScript", "holdTime");
        offHoldPointDelay = fieldOffset(kGameImage, "", "HoldPointScript", "delay");
        offBombReload = fieldOffset(kGameImage, "", "BombScript", "reloadTime");

        installHook(mKubeBan, &origKubeBan, reinterpret_cast<void *>(hk_KubeBan));
        installHook(mOHBanned, &origOHBanned, reinterpret_cast<void *>(hk_OHBanned));
        installHook(mGPSBanPlayer, &origGPSBanPlayer, reinterpret_cast<void *>(hk_GPSBanPlayer));
        installHook(mGPSDetectCopy, &origGPSDetectCopy, reinterpret_cast<void *>(hk_GPSDetectCopy));
        installHook(mBCSInvSpeed, &origBCSInvSpeed, reinterpret_cast<void *>(hk_BCSInvSpeed));
        installHook(mDuelACDie, &origDuelACDie, reinterpret_cast<void *>(hk_DuelACDie));
        installHook(mPSDuelKill, &origPSDuelKill, reinterpret_cast<void *>(hk_PSDuelKill));
        installHook(mPSValidKiller, &origPSValidKiller, reinterpret_cast<void *>(hk_PSValidKiller));
        installHook(mPSCheckDamage, &origPSCheckDamage, reinterpret_cast<void *>(hk_PSCheckDamage));
        installHook(mPSValidPVE, &origPSValidPVE, reinterpret_cast<void *>(hk_PSValidPVE));
        installHook(mBCSValidItemDamage, &origBCSValidItemDamage, reinterpret_cast<void *>(hk_BCSValidItemDamage));
        installHook(mInventoryOk, &origInventoryOk, reinterpret_cast<void *>(hk_InventoryOk));
        installHook(mRewardOk, &origRewardOk, reinterpret_cast<void *>(hk_RewardOk));
        installHook(mACMonSlow, &origACMonSlow, reinterpret_cast<void *>(hk_ACMonSlow));
        installHook(mACMonMy, &origACMonMy, reinterpret_cast<void *>(hk_ACMonMy));
        installHook(mACMonStatic, &origACMonStatic, reinterpret_cast<void *>(hk_ACMonStatic));
        installHook(mObscuredStart, &origObscuredStart, reinterpret_cast<void *>(hk_ObscuredStart));
        installHook(mObscuredDetected, &origObscuredDetected, reinterpret_cast<void *>(hk_ObscuredDetected));
        installHook(mSpeedDetectorStart, &origSpeedDetectorStart, reinterpret_cast<void *>(hk_SpeedDetectorStart));
        installHook(mWallDetectorStart, &origWallDetectorStart, reinterpret_cast<void *>(hk_WallDetectorStart));
        installHook(mWallDetectorDetect, &origWallDetectorDetect, reinterpret_cast<void *>(hk_WallDetectorDetect));
        installHook(mInjectionStart, &origInjectionStart, reinterpret_cast<void *>(hk_InjectionStart));
        installHook(mInjectionDetected, &origInjectionDetected, reinterpret_cast<void *>(hk_InjectionDetected));
        installHook(mBarkDogEat, &origBarkDogEat, reinterpret_cast<void *>(hk_BarkDogEat));
        installHook(mZEvalExec, &origZEvalExec, reinterpret_cast<void *>(hk_ZEvalExec));
        installHook(mNetworkKick, &origNetworkKick, reinterpret_cast<void *>(hk_NetworkKick));
        installHook(mNetworkBan, &origNetworkBan, reinterpret_cast<void *>(hk_NetworkBan));
        installHook(mNetworkClose, &origNetworkClose, reinterpret_cast<void *>(hk_NetworkClose));
        installHook(mCalcShotPoint, &origCalcShotPoint, reinterpret_cast<void *>(hk_CalcShotPoint));
        installHook(mBulletDamage, &origBulletDamage, reinterpret_cast<void *>(hk_BulletDamage));
        installHook(mBulletRaycast, &origBulletRaycast, reinterpret_cast<void *>(hk_BulletRaycast));
        installHook(mFPSRecoil, &origFPSRecoil, reinterpret_cast<void *>(hk_FPSRecoil));
        installHook(mFPSCalcRecoil, &origFPSCalcRecoil, reinterpret_cast<void *>(hk_FPSCalcRecoil));
        installHook(mRecoilMotionTick, &origRecoilMotionTick, reinterpret_cast<void *>(hk_RecoilMotionTick));
        installHook(mPSCalcRecoilCam, &origPSCalcRecoilCam, reinterpret_cast<void *>(hk_PSCalcRecoilCam));
        installHook(mPSSetRecoilAccuracy, &origPSSetRecoilAccuracy, reinterpret_cast<void *>(hk_PSSetRecoilAccuracy));
        installHook(mPSAccuracy, &origPSAccuracy, reinterpret_cast<void *>(hk_PSAccuracy));
        installHook(mSmoothShake, &origSmoothShake, reinterpret_cast<void *>(hk_SmoothShake));
        installHook(mSwayTick, &origSwayTick, reinterpret_cast<void *>(hk_SwayTick));
        installHook(mWeaponDeltaShot, &origWeaponDeltaShot, reinterpret_cast<void *>(hk_WeaponDeltaShot));
        installHook(mPSDamageMul, &origPSDamageMul, reinterpret_cast<void *>(hk_PSDamageMul));
        installHook(mPSReloadMul, &origPSReloadMul, reinterpret_cast<void *>(hk_PSReloadMul));
        installHook(mPSNeedAmmo, &origPSNeedAmmo, reinterpret_cast<void *>(hk_PSNeedAmmo));
        installHook(mWeaponEmptyClip, &origWeaponEmptyClip, reinterpret_cast<void *>(hk_WeaponEmptyClip));
        installHook(mShotgunTrace, &origShotgunTrace, reinterpret_cast<void *>(hk_ShotgunTrace));
        installHook(mBurstWeaponShot, &origBurstWeaponShot, reinterpret_cast<void *>(hk_BurstWeaponShot));
        installHook(mWeaponCanShoot, &origWeaponCanShoot, reinterpret_cast<void *>(hk_WeaponCanShoot));
        installHook(mWeaponValidAnim, &origWeaponValidAnim, reinterpret_cast<void *>(hk_WeaponValidAnim));
        installHook(mGrenadeStart, &origGrenadeStart, reinterpret_cast<void *>(hk_GrenadeStart));
        installHook(mExplosion, &origExplosion, reinterpret_cast<void *>(hk_Explosion));
        installHook(mPSRealDamage, &origPSRealDamage, reinterpret_cast<void *>(hk_PSRealDamage));
        installHook(mPSApplyFlash, &origPSApplyFlash, reinterpret_cast<void *>(hk_PSApplyFlash));
        installHook(mPSDrawFlash, &origPSDrawFlash, reinterpret_cast<void *>(hk_PSDrawFlash));
        installHook(mPSFreeze, &origPSFreeze, reinterpret_cast<void *>(hk_PSFreeze));
        installHook(mPSSetSpeed, &origPSSetSpeed, reinterpret_cast<void *>(hk_PSSetSpeed));
        installHook(mPSRunSpeed, &origPSRunSpeed, reinterpret_cast<void *>(hk_PSRunSpeed));
        installHook(mPSHasPerk, &origPSHasPerk, reinterpret_cast<void *>(hk_PSHasPerk));
        installHook(mPSStamina, &origPSStamina, reinterpret_cast<void *>(hk_PSStamina));
        installHook(mPSGrounded, &origPSGrounded, reinterpret_cast<void *>(hk_PSGrounded));
        installHook(mBombReload, &origBombReload, reinterpret_cast<void *>(hk_BombReload));
        installHook(mHoldUpdate, &origHoldUpdate, reinterpret_cast<void *>(hk_HoldUpdate));
        installHook(mTerminalUpdate, &origTerminalUpdate, reinterpret_cast<void *>(hk_TerminalUpdate));
        installHook(mHoldPointUpdate, &origHoldPointUpdate, reinterpret_cast<void *>(hk_HoldPointUpdate));
        installHook(mOHUpdate, &origOHUpdate, reinterpret_cast<void *>(hk_OHUpdate));
        installHook(mGameTypeNames, &origGameTypeNames, reinterpret_cast<void *>(hk_GameTypeNames));
        installHook(mPawnShowName, &origPawnShowName, reinterpret_cast<void *>(hk_PawnShowName));
        installHook(mGameTypeRadar, &origGameTypeRadar, reinterpret_cast<void *>(hk_GameTypeRadar));
        installHook(mPawnSetVisible, &origPawnSetVisible, reinterpret_cast<void *>(hk_PawnSetVisible));
        installHook(mDreadSmoke, &origDreadSmoke, reinterpret_cast<void *>(hk_DreadSmoke));
        installHook(mTrapUpdate, &origTrapUpdate, reinterpret_cast<void *>(hk_TrapUpdate));
        installHook(mFogUpdate, &origFogUpdate, reinterpret_cast<void *>(hk_FogUpdate));
        installHook(mFPSAnimateFov, &origFPSAnimateFov, reinterpret_cast<void *>(hk_FPSAnimateFov));
        installHook(mBotFire, &origBotFire, reinterpret_cast<void *>(hk_BotFire));
        installHook(mEnemyFire, &origEnemyFire, reinterpret_cast<void *>(hk_EnemyFire));
        installHook(mMonsterCreateHit, &origMonsterCreateHit, reinterpret_cast<void *>(hk_MonsterCreateHit));
        installHook(mMonsterInit, &origMonsterInit, reinterpret_cast<void *>(hk_MonsterInit));
        installHook(mEnemyRespawn, &origEnemyRespawn, reinterpret_cast<void *>(hk_EnemyRespawn));
        installHook(mLabAddSecret, &origLabAddSecret, reinterpret_cast<void *>(hk_LabAddSecret));
        installHook(mInterstitialShow, &origInterstitialShow, reinterpret_cast<void *>(hk_InterstitialShow));
        installHook(mXAdsIsTime, &origXAdsIsTime, reinterpret_cast<void *>(hk_XAdsIsTime));
        installHook(mMaxShowInter, &origMaxShowInter, reinterpret_cast<void *>(hk_MaxShowInter));
        installHook(mMaxShowAppOpen, &origMaxShowAppOpen, reinterpret_cast<void *>(hk_MaxShowAppOpen));
        installHook(mMaxShowBanner, &origMaxShowBanner, reinterpret_cast<void *>(hk_MaxShowBanner));
        installHook(mRewardIsReady, &origRewardIsReady, reinterpret_cast<void *>(hk_RewardReady));
        installHook(mMaxRewardReady, &origMaxRewardReady, reinterpret_cast<void *>(hk_MaxRewardReady));
        installHook(mRewardShow, &origRewardShow, reinterpret_cast<void *>(hk_RewardShow));
        installHook(mGPSAdsDelay, &origGPSAdsDelay, reinterpret_cast<void *>(hk_GPSAdsDelay));
        installHook(mRewardBoxDelay, &origRewardBoxDelay, reinterpret_cast<void *>(hk_RewardBoxDelay));
        installHook(mInventoryWeapon, &origInventoryWeapon, reinterpret_cast<void *>(hk_InventoryWeapon));
        installHook(mInventorySkin, &origInventorySkin, reinterpret_cast<void *>(hk_InventorySkin));
        installHook(mInventoryCanUse, &origInventoryCanUse, reinterpret_cast<void *>(hk_InventoryCanUse));
        installHook(mWeaponNeedUnlock, &origWeaponNeedUnlock, reinterpret_cast<void *>(hk_WeaponNeedUnlock));
        installHook(mWeaponNeedCareer, &origWeaponNeedCareer, reinterpret_cast<void *>(hk_WeaponNeedCareer));
        installHook(mWeaponUpgradeLocked, &origWeaponUpgradeLocked, reinterpret_cast<void *>(hk_WeaponUpgradeLocked));
        installHook(mSkinHasItem, &origSkinHasItem, reinterpret_cast<void *>(hk_SkinHasItem));
        installHook(mProfileHasItem, &origProfileHasItem, reinterpret_cast<void *>(hk_ProfileHasItem));
        installHook(mAvatarCanUse, &origAvatarCanUse, reinterpret_cast<void *>(hk_AvatarCanUse));
        installHook(mPSSkinValid, &origPSSkinValid, reinterpret_cast<void *>(hk_PSSkinValid));
        installHook(mShopMoney, &origShopMoney, reinterpret_cast<void *>(hk_ShopMoney));
        installHook(mShopRecalc, &origShopRecalc, reinterpret_cast<void *>(hk_ShopRecalc));
        installHook(mGPSVip, &origGPSVip, reinterpret_cast<void *>(hk_GPSVip));

        gInstalled.store(true);
        gReady.store(true);
        ALOGD("reference hooks installed");
        return;
    }
    ALOGD("reference hooks gave up");
}

void *referenceThread(void *) {
    resolveAndInstall();
    return nullptr;
}

struct MenuMap {
    int menu;
    int ref;
};

const MenuMap kMenuRefMap[] = {
        {64, 5}, {65, 6}, {66, 7}, {67, 8}, {68, 9}, {69, 10}, {70, 11}, {71, 12}, {72, 13},
        {73, 14}, {74, 15}, {75, 16}, {76, 17}, {77, 18}, {78, 19}, {79, 20}, {80, 21},
        {81, 3}, {82, 4}, {84, 33}, {85, 61}, {86, 34}, {87, 62}, {88, 35}, {89, 63},
        {90, 64}, {91, 65}, {92, 68}, {93, 66}, {94, 67}, {95, 69}, {96, 70}, {97, 36},
        {98, 37}, {99, 38}, {100, 39}, {101, 40}, {102, 41}, {104, 47}, {105, 48},
        {106, 49}, {107, 28}, {108, 45}, {109, 46}, {111, 26}, {112, 27}, {113, 30},
        {114, 31}, {115, 32}, {117, 22}, {118, 23}, {119, 24}, {120, 25}, {121, 29},
        {122, 42}, {123, 43}, {124, 44}, {126, 50}, {127, 53}, {128, 51}, {129, 52},
        {130, 54}, {131, 55}, {132, 56}, {133, 57}, {134, 58}, {135, 59}, {136, 60},
};

void initializeDefaults() {
    static bool initialized = false;
    if (initialized) {
        return;
    }
    initialized = true;
    gStateBool[FEAT_ANTIBAN].store(true);
    gStateBool[FEAT_BARKDOG_BYPASS].store(true);
    gStateBool[FEAT_LAB_SAFE_LIMIT].store(true);
    gStateFloat[FEAT_AIM_FOV].store(85.0f);
    gStateFloat[FEAT_SILENT_FOV].store(25.0f);
    gStateFloat[FEAT_FIRE_RATE].store(1.0f);
    gStateFloat[FEAT_DAMAGE_MULT].store(1.0f);
    gStateFloat[FEAT_SPEED_MULT].store(1.0f);
    gStateFloat[FEAT_JUMP_MULT].store(1.0f);
    gStateFloat[FEAT_FOV_VAL].store(0.0f);
    gStateInt[FEAT_SHOTGUN_PELLETS].store(8);
    gStateInt[FEAT_BURST_SHOTS].store(3);
    gStateInt[FEAT_ESP_LINE_POS].store(2);
    gStateInt[FEAT_FAKE_LAG_MS].store(150);
}

}

void start(JavaVM *) {
    initializeDefaults();
    if (gStarted.exchange(true)) {
        return;
    }
    pthread_t thread;
    if (pthread_create(&thread, nullptr, referenceThread, nullptr) == 0) {
        pthread_detach(thread);
    }
}

void applyFeatureChange(int feature, bool isEnabled, int value, const std::string &text) {
    initializeDefaults();
    if (feature <= 0 || feature >= FEAT_COUNT) {
        return;
    }
    gStateBool[feature].store(isEnabled);
    gStateInt[feature].store(value);
    switch (feature) {
        case FEAT_AIM_FOV:
        case FEAT_SILENT_FOV:
        case FEAT_FOV_VAL:
            gStateFloat[feature].store(static_cast<float>(value));
            break;
        case FEAT_FIRE_RATE:
        case FEAT_DAMAGE_MULT:
        case FEAT_SPEED_MULT:
        case FEAT_JUMP_MULT:
            gStateFloat[feature].store(static_cast<float>(value) / 10.0f);
            break;
        case FEAT_DEV_INPUT_TEXT: {
            std::lock_guard<std::mutex> lock(gTextMutex);
            gText = text;
            break;
        }
        case FEAT_TELEPORT_UP:
            if (isEnabled) gReqTeleportUp.store(true);
            break;
        case FEAT_EXEC_CMD_BTN:
            if (isEnabled) gReqExecCmd.store(true);
            break;
        case FEAT_EXEC_LUA_BTN:
            if (isEnabled) gReqExecLua.store(true);
            break;
        case FEAT_CLAIM_MASTER:
            if (isEnabled) gReqClaimMaster.store(true);
            break;
        case FEAT_RESTART_ROUND:
            if (isEnabled) gReqRestartRound.store(true);
            break;
        case FEAT_ADD_SCORE:
            if (isEnabled) gReqAddScore.store(true);
            break;
        case FEAT_SPAWN_MONSTER:
            if (isEnabled) gReqSpawnMonster.store(true);
            break;
        case FEAT_RETRY:
            if (isEnabled) gReqRetry.store(true);
            break;
        default:
            break;
    }
}

bool getFeatureBool(int feature) {
    if (feature <= 0 || feature >= FEAT_COUNT) {
        return false;
    }
    return gStateBool[feature].load();
}

std::vector<std::string> getEspData() {
    std::lock_guard<std::mutex> lock(gEspMutex);
    return gEspLines;
}

int mapFeature(int feature) {
    switch (feature) {
        case 0: return FEAT_GODMODE;
        case 1: return FEAT_INF_AMMO;
        case 2: return FEAT_NO_RECOIL;
        case 3: return FEAT_NO_SPREAD;
        case 4: return FEAT_FAST_RELOAD;
        case 5: return FEAT_NO_FALL;
        case 6: return FEAT_JUMP_MULT;
        case 7: return FEAT_SPEED_MULT;
        case 8: return FEAT_DAMAGE_MULT;
        case 10: return FEAT_ESP_BOX;
        case 11: return FEAT_AIMBOT;
        case 12: return FEAT_AUTOFIRE;
        case 16: return FEAT_AIR_JUMP;
        case 22: return FEAT_ANTIBAN;
        case 23: return FEAT_UNLOCK_ALL;
        case 26: return FEAT_AUTOFIRE;
        case 29: return FEAT_ESP_DISTANCE;
        case 32: return FEAT_JUMP_MULT;
        case 35: return FEAT_ESP_LINE;
        case 36: return FEAT_ESP_BOX;
        case 37: return FEAT_SILENT_AIM;
        case 38: return FEAT_SILENT_AIM;
        case 39: return FEAT_WALLBANG;
        case 40: return FEAT_AIM_FOV;
        case 41: return FEAT_SILENT_FOV;
        case 42: return FEAT_ESP_NAME;
        case 43: return FEAT_ESP_HEALTH;
        case 45: return FEAT_ESP_SKELETON;
        case 46: return FEAT_ESP_DISTANCE;
        case 47: return FEAT_RADAR_ALL;
        case 50: return FEAT_NO_FOG;
        case 54: return FEAT_ESP_LINE_POS;
        case 61: return FEAT_FOV_VAL;
        default:
            break;
    }
    for (const MenuMap &entry : kMenuRefMap) {
        if (entry.menu == feature) {
            return entry.ref;
        }
    }
    return 0;
}

bool isReady() {
    return gReady.load();
}

}
}
