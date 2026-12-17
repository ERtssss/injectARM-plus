#include <jni.h>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <unistd.h>

#include "Includes/Logger.h"
#include "Includes/obfuscate.h"
#include "Client/includes/Setup.h"
#include "Client/includes/Menu.h"
#include "Client/Sources/Socket/Socket.h"
#include "Client/Sources/Socket/request.h"

static InjectClientSocket client;
static std::mutex gClientMutex;

static void fillRequest(Request &request, int mode, int value, bool boolean, int intValue, const char *text) {
    memset(&request, 0, sizeof(request));
    request.Mode = mode;
    request.value = value;
    request.boolean = boolean;
    request.intValue = intValue;
    strncpy(request.package, INJECT_TARGET_PACKAGE, sizeof(request.package) - 1);
    if (text != nullptr) {
        strncpy(request.text, text, sizeof(request.text) - 1);
    }
}

static bool sendOnce(int mode, int value, bool boolean, int intValue = 0, const char *text = nullptr, Response *outResponse = nullptr) {
    Request request{};
    fillRequest(request, mode, value, boolean, intValue, text);
    if (!client.send(&request, sizeof(request))) {
        return false;
    }
    Response response{};
    size_t length = client.receive(&response, sizeof(response));
    if (length != sizeof(response) || !response.Success) {
        return false;
    }
    if (outResponse != nullptr) {
        *outResponse = response;
    }
    return true;
}

bool isSConnected() {
    std::lock_guard<std::mutex> lock(gClientMutex);
    return client.connected;
}

int connectLocked() {
    if (client.connected) {
        return 0;
    }
    LOGD("client connecting...");
    for (int attempt = 0; attempt < 100; attempt++) {
        client = InjectClientSocket();
        if (client.Create() && client.Connect() && sendOnce(InitMode, 0, false)) {
            LOGD("client connected attempt=%d", attempt);
            return 0;
        }
        client.Close();
        usleep(100000);
    }
    return -1;
}

bool Send(int mode, int value, bool boolean, int intValue, const char *text) {
    std::lock_guard<std::mutex> lock(gClientMutex);
    if (!client.connected && connectLocked() != 0) {
        return false;
    }
    if (!sendOnce(mode, value, boolean, intValue, text)) {
        client.Close();
        if (connectLocked() != 0) {
            return false;
        }
        return sendOnce(mode, value, boolean, intValue, text);
    }
    return true;
}

bool SendEspData(char *out, int outSize, int *count) {
    if (out == nullptr || outSize <= 0) return false;
    out[0] = 0;
    if (count != nullptr) *count = 0;
    std::lock_guard<std::mutex> lock(gClientMutex);
    if (!client.connected && connectLocked() != 0) {
        return false;
    }
    Response response{};
    if (!sendOnce(EspDataMode, 0, false, 0, nullptr, &response)) {
        client.Close();
        if (connectLocked() != 0) {
            return false;
        }
        if (!sendOnce(EspDataMode, 0, false, 0, nullptr, &response)) {
            return false;
        }
    }
    int n = response.count;
    if (n < 0) n = 0;
    if (count != nullptr) *count = n;
    size_t maxCopy = (size_t)outSize - 1;
    size_t copyLen = strnlen(response.data, sizeof(response.data));
    if (copyLen > maxCopy) copyLen = maxCopy;
    memcpy(out, response.data, copyLen);
    out[copyLen] = 0;
    return true;
}

int startClient() {
    std::lock_guard<std::mutex> lock(gClientMutex);
    return connectLocked();
}

void stopClient() {
    std::lock_guard<std::mutex> lock(gClientMutex);
    if (client.connected) {
        sendOnce(StopMode, 0, false);
    }
    client.Close();
}

bool findLibraryInMaps(const char *name) {
    FILE *maps = fopen("/proc/self/maps", "r");
    if (maps == nullptr) {
        return false;
    }
    char line[512];
    while (fgets(line, sizeof(line), maps) != nullptr) {
        if (strstr(line, name) != nullptr) {
            fclose(maps);
            return true;
        }
    }
    fclose(maps);
    return false;
}

jboolean JNICALL MenuIsConnected(JNIEnv *, jobject) {
    return isSConnected() ? JNI_TRUE : JNI_FALSE;
}

void JNICALL MenuInitServer(JNIEnv *, jobject) {
    startClient();
}

jstring JNICALL MenuDiag(JNIEnv *env, jobject) {
    char buffer[256];
    bool connected = isSConnected();
    snprintf(buffer, sizeof(buffer), "sock:%d", connected ? 1 : 0);
    return env->NewStringUTF(buffer);
}

jboolean JNICALL MenuIsGameLibLoaded(JNIEnv *, jobject) {
    return findLibraryInMaps("libil2cpp.so") ? JNI_TRUE : JNI_FALSE;
}

void JNICALL MenuStop(JNIEnv *, jobject) {
    stopClient();
}

jobjectArray GetFeatureList(JNIEnv *env, jobject) {
    const char *features[] = {
            OBFUSCATE("Toggle_No death"),
            OBFUSCATE("Toggle_Infinite ammo"),
            OBFUSCATE("Toggle_No recoil"),
            OBFUSCATE("Toggle_No spread"),
            OBFUSCATE("Toggle_Fast reload"),
            OBFUSCATE("Toggle_No fall damage"),
            OBFUSCATE("Toggle_Super jump"),
            OBFUSCATE("SeekBar_Speed multiplier_1_50"),
            OBFUSCATE("SeekBar_Damage multiplier_1_50"),
            OBFUSCATE("SeekBar_Weapon damage_1_50"),
            OBFUSCATE("Toggle_ESP"),
            OBFUSCATE("Toggle_Aimbot"),
            OBFUSCATE("Toggle_Rapid fire"),
            OBFUSCATE("Toggle_Always silenced"),
            OBFUSCATE("Toggle_Auto respawn"),
            OBFUSCATE("Toggle_Fly hack"),
            OBFUSCATE("Toggle_Climb jumping"),
            OBFUSCATE("SeekBar_Fly speed_1_20"),
            OBFUSCATE("Toggle_Spin bot"),
            OBFUSCATE("SeekBar_Spin speed_1_20"),
            OBFUSCATE("Toggle_Giant enemy"),
            OBFUSCATE("SeekBar_Giant size_1_50"),
            OBFUSCATE("Toggle_Anti cheat bypass"),
            OBFUSCATE("Toggle_Unlocked skins"),
            OBFUSCATE("Toggle_TeleKill"),
            OBFUSCATE("Toggle_Underground"),
            OBFUSCATE("Toggle_Auto fire aim"),
            OBFUSCATE("Toggle_Killfeed spoofer"),
            OBFUSCATE("Toggle_Teleport player"),
            OBFUSCATE("SeekBar_ESP distance_1_500"),
            OBFUSCATE("SeekBar_Aim distance_1_500"),
            OBFUSCATE("SeekBar_Auto fire delay_1_100"),
            OBFUSCATE("SeekBar_Jump multiplier_1_10"),
            OBFUSCATE("SeekBar_Underground depth_1_30"),
            OBFUSCATE("Spinner_Aim bone_Head,Chest,Pelvis"),
            OBFUSCATE("Toggle_ESP line?TRUE"),
            OBFUSCATE("Toggle_ESP box?TRUE"),
            OBFUSCATE("Toggle_Silent aim 360"),
            OBFUSCATE("Toggle_Silent aim screen FOV"),
            OBFUSCATE("Toggle_Silent aim LOS"),
            OBFUSCATE("SeekBar_Aim FOV_1_180"),
            OBFUSCATE("SeekBar_Screen radius_30_500"),
            OBFUSCATE("Toggle_ESP name?TRUE"),
            OBFUSCATE("Toggle_ESP health?TRUE"),
            OBFUSCATE("Toggle_ESP weapon?TRUE"),
            OBFUSCATE("Toggle_ESP skeleton"),
            OBFUSCATE("Toggle_ESP distance?TRUE"),
            OBFUSCATE("Toggle_ESP radar"),
            OBFUSCATE("SeekBar_Radar range_20_200"),
            OBFUSCATE("Toggle_Chams"),
            OBFUSCATE("Toggle_Black sky"),
            OBFUSCATE("Toggle_Device spoofer"),
            OBFUSCATE("Toggle_ESP offscreen arrows"),
            OBFUSCATE("Toggle_ESP outline"),
            OBFUSCATE("Spinner_Line position_Bottom,Middle,Top,Left,Right"),
            OBFUSCATE("Toggle_ESP teammates"),
            OBFUSCATE("Toggle_Aimbot FOV circle"),
            OBFUSCATE("SeekBar_Aim smoothing_1_100"),
            OBFUSCATE("Toggle_Crosshair"),
            OBFUSCATE("Toggle_FPS counter"),
            OBFUSCATE("Toggle_Watermark"),
            OBFUSCATE("SeekBar_Camera FOV_0_120"),
            OBFUSCATE("ColorPicker_ESP color"),
            OBFUSCATE("Category_Reference Aim & Bullet"),
            OBFUSCATE("Toggle_Built-in Aimbot"),
            OBFUSCATE("SeekBar_Aimbot FOV_10_180"),
            OBFUSCATE("Toggle_Auto-Fire"),
            OBFUSCATE("Toggle_Silent Aim (Headshot)"),
            OBFUSCATE("SeekBar_Silent Aim FOV_5_180"),
            OBFUSCATE("Toggle_Wallbang & Max Range"),
            OBFUSCATE("Toggle_No Recoil"),
            OBFUSCATE("Toggle_No Spread"),
            OBFUSCATE("Toggle_No Camera Shake & Sway"),
            OBFUSCATE("SeekBar_Fire Rate (10=1.0x)_10_100"),
            OBFUSCATE("SeekBar_Damage Multiplier (10=1.0x)_10_200"),
            OBFUSCATE("Toggle_Instant Reload"),
            OBFUSCATE("Toggle_Infinite Ammo"),
            OBFUSCATE("SeekBar_Shotgun Pellets_1_30"),
            OBFUSCATE("SeekBar_Burst Fire Shots_1_15"),
            OBFUSCATE("Toggle_Always Shoot (Run & Jump)"),
            OBFUSCATE("Toggle_Grenade Homing & Big Radius"),
            OBFUSCATE("Toggle_Log Server Lua (ZEvalEngine)"),
            OBFUSCATE("Toggle_Anti-Kick & Anti-RoomBan_True"),
            OBFUSCATE("Category_Reference ESP Overlay"),
            OBFUSCATE("Toggle_ESP Box Simple (2D)"),
            OBFUSCATE("Toggle_ESP Box 3D"),
            OBFUSCATE("Toggle_ESP Line"),
            OBFUSCATE("Spinner_ESP Line Origin_Up,Middle,Down,Left,Right"),
            OBFUSCATE("Toggle_ESP Health"),
            OBFUSCATE("Toggle_ESP Name"),
            OBFUSCATE("Toggle_ESP Distance"),
            OBFUSCATE("Toggle_ESP Skeleton (Animated)"),
            OBFUSCATE("Toggle_Bullet Tracing (0.8s)"),
            OBFUSCATE("Toggle_Enemy Look Direction"),
            OBFUSCATE("Toggle_Enemy Trail (Last 10m)"),
            OBFUSCATE("SeekBar_ESP Offset X_-100_100"),
            OBFUSCATE("SeekBar_ESP Offset Y_-100_100"),
            OBFUSCATE("Toggle_Wallhack Names"),
            OBFUSCATE("Toggle_Always-On Enemy Radar"),
            OBFUSCATE("Toggle_Reveal Invisible & Traps"),
            OBFUSCATE("Toggle_No Fog"),
            OBFUSCATE("SeekBar_Camera FOV (0=Off)_0_130"),
            OBFUSCATE("Toggle_3rd Person View"),
            OBFUSCATE("Category_Unlocks & Shop"),
            OBFUSCATE("Toggle_Unlock All Weapons/Skins/Chars"),
            OBFUSCATE("Toggle_Free Bomb-Mode Shop"),
            OBFUSCATE("Toggle_Local VIP Status"),
            OBFUSCATE("Toggle_Unlock All Character Perks"),
            OBFUSCATE("Toggle_No Interstitial & Banner Ads"),
            OBFUSCATE("Toggle_Instant Rewarded Ads (No Wait)"),
            OBFUSCATE("Category_Movement & Bomb"),
            OBFUSCATE("SeekBar_Speed Multiplier (10=1.0x)_10_50"),
            OBFUSCATE("SeekBar_Jump & Low Gravity (10=1.0x)_10_40"),
            OBFUSCATE("Toggle_AirJump / Walk in Air"),
            OBFUSCATE("Button_Teleport Up (+10m)"),
            OBFUSCATE("Toggle_Instant Bomb Plant/Defuse/Hack"),
            OBFUSCATE("Category_Survival & PVE"),
            OBFUSCATE("Toggle_GodMode (Local Player)"),
            OBFUSCATE("Toggle_Anti-Flash"),
            OBFUSCATE("Toggle_Anti-Freeze & Anti-Slow"),
            OBFUSCATE("Toggle_No Fall Damage"),
            OBFUSCATE("Toggle_Infinite Stamina & Fast Regen"),
            OBFUSCATE("Toggle_Freeze / Pacify Bots & Mobs"),
            OBFUSCATE("Toggle_1-Hit Kill Mobs & Bots"),
            OBFUSCATE("Toggle_Safe Lab Secret Limiter_True"),
            OBFUSCATE("Category_Console & Network"),
            OBFUSCATE("Toggle_Show Dev GUIConsole"),
            OBFUSCATE("InputText_Command / Lua Code"),
            OBFUSCATE("Button_Execute GUIConsole Command"),
            OBFUSCATE("Button_Execute ZEval Lua Code"),
            OBFUSCATE("Toggle_Photon Fake Lag (LagSwitch)"),
            OBFUSCATE("SeekBar_Fake Lag Delay (ms)_50_1000"),
            OBFUSCATE("Button_Claim MasterClient"),
            OBFUSCATE("Button_Restart Round (Master)"),
            OBFUSCATE("Button_Add Team 1 Score +10"),
            OBFUSCATE("Button_Spawn Zombie at Me"),
            OBFUSCATE("Button_Retry Auto-Update Hooks"),
            OBFUSCATE("Category_Creator Links"),
            OBFUSCATE("ButtonLink_Telegram Channel_https://t.me/ImGui_Source_FIXNEY"),
            OBFUSCATE("ButtonLink_Telegram Channel_https://t.me/il2cpp_src"),
    };
    int count = static_cast<int>(sizeof(features) / sizeof(features[0]));
    jobjectArray result = env->NewObjectArray(count, env->FindClass(OBFUSCATE("java/lang/String")),
                                              env->NewStringUTF(""));
    for (int i = 0; i < count; i++) {
        env->SetObjectArrayElement(result, i, env->NewStringUTF(features[i]));
    }
    return result;
}

void Changes(JNIEnv *env, jclass, jobject, jint featNum, jstring featName, jint value,
             jboolean boolean, jstring str) {
    const char *name = featName != nullptr ? env->GetStringUTFChars(featName, nullptr) : "";
    const char *text = str != nullptr ? env->GetStringUTFChars(str, nullptr) : nullptr;
    LOGD("feature %d %s value=%d bool=%d", featNum, name, value, boolean);
    bool sent = Send(HackMode, featNum, boolean == JNI_TRUE, value, text);
    LOGD("feature send %d %s", featNum, sent ? "ok" : "fail");
    if (str != nullptr) env->ReleaseStringUTFChars(str, text);
    if (featName != nullptr) env->ReleaseStringUTFChars(featName, name);
}

jstring MenuGetEspData(JNIEnv *env, jobject) {
    char buffer[INJECT_ESP_DATA_MAX];
    int count = 0;
    if (!SendEspData(buffer, sizeof(buffer), &count)) {
        return env->NewStringUTF("");
    }
    return env->NewStringUTF(buffer);
}

int RegisterMenu(JNIEnv *env) {
    JNINativeMethod methods[] = {
            {OBFUSCATE("Icon"), OBFUSCATE("()Ljava/lang/String;"), reinterpret_cast<void *>(Icon)},
            {OBFUSCATE("IconWebViewData"), OBFUSCATE("()Ljava/lang/String;"), reinterpret_cast<void *>(IconWebViewData)},
            {OBFUSCATE("Init"), OBFUSCATE("(Landroid/content/Context;Landroid/widget/TextView;Landroid/widget/TextView;)V"), reinterpret_cast<void *>(Init)},
            {OBFUSCATE("SettingsList"), OBFUSCATE("()[Ljava/lang/String;"), reinterpret_cast<void *>(SettingsList)},
            {OBFUSCATE("GetFeatureList"), OBFUSCATE("()[Ljava/lang/String;"), reinterpret_cast<void *>(GetFeatureList)},
            {OBFUSCATE("IsConnected"), OBFUSCATE("()Z"), reinterpret_cast<void *>(MenuIsConnected)},
            {OBFUSCATE("IsGameLibLoaded"), OBFUSCATE("()Z"), reinterpret_cast<void *>(MenuIsGameLibLoaded)},
            {OBFUSCATE("Diag"), OBFUSCATE("()Ljava/lang/String;"), reinterpret_cast<void *>(MenuDiag)},
            {OBFUSCATE("InitServer"), OBFUSCATE("()V"), reinterpret_cast<void *>(MenuInitServer)},
            {OBFUSCATE("Stop"), OBFUSCATE("()V"), reinterpret_cast<void *>(MenuStop)},
            {OBFUSCATE("GetEspData"), OBFUSCATE("()Ljava/lang/String;"), reinterpret_cast<void *>(MenuGetEspData)},
    };
    jclass clazz = env->FindClass(OBFUSCATE("com/android/support/Menu"));
    if (clazz == nullptr) {
        return JNI_ERR;
    }
    return env->RegisterNatives(clazz, methods, sizeof(methods) / sizeof(methods[0])) == 0 ? JNI_OK : JNI_ERR;
}

int RegisterPreferences(JNIEnv *env) {
    JNINativeMethod methods[] = {
            {OBFUSCATE("Changes"), OBFUSCATE("(Landroid/content/Context;ILjava/lang/String;IZLjava/lang/String;)V"), reinterpret_cast<void *>(Changes)},
    };
    jclass clazz = env->FindClass(OBFUSCATE("com/android/support/Preferences"));
    if (clazz == nullptr) {
        return JNI_ERR;
    }
    return env->RegisterNatives(clazz, methods, sizeof(methods) / sizeof(methods[0])) == 0 ? JNI_OK : JNI_ERR;
}

int RegisterMain(JNIEnv *env) {
    JNINativeMethod methods[] = {
            {OBFUSCATE("CheckOverlayPermission"), OBFUSCATE("(Landroid/content/Context;)V"), reinterpret_cast<void *>(CheckOverlayPermission)},
    };
    jclass clazz = env->FindClass(OBFUSCATE("com/android/support/Main"));
    if (clazz == nullptr) {
        return JNI_ERR;
    }
    return env->RegisterNatives(clazz, methods, sizeof(methods) / sizeof(methods[0])) == 0 ? JNI_OK : JNI_ERR;
}

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM *vm, void *) {
    JNIEnv *env = nullptr;
    if (vm->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6) != JNI_OK) {
        return JNI_EVERSION;
    }
    if (RegisterMenu(env) != JNI_OK || RegisterPreferences(env) != JNI_OK || RegisterMain(env) != JNI_OK) {
        return JNI_ERR;
    }
    return JNI_VERSION_1_6;
}
