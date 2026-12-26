#include <jni.h>
#include <atomic>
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
static std::atomic<bool> gConnected(false);

bool sendOnce(int mode, int value, bool boolean, int intValue = 0) {
    Request request{};
    request.Mode = mode;
    request.value = value;
    request.boolean = boolean;
    request.intValue = intValue;
    strncpy(request.package, INJECT_TARGET_PACKAGE, sizeof(request.package) - 1);
    if (!client.send(&request, sizeof(request))) {
        return false;
    }
    Response response{};
    size_t length = client.receive(&response, sizeof(response));
    return length == sizeof(response) && response.Success;
}

bool isSConnected() {
    return gConnected.load();
}

int connectLocked() {
    if (client.connected) {
        return 0;
    }
    LOGD("client connecting...");
    for (int attempt = 0; attempt < 20; attempt++) {
        client = InjectClientSocket();
        if (client.Create() && client.Connect() && sendOnce(InitMode, 0, false)) {
            gConnected.store(true);
            LOGD("client connected attempt=%d", attempt);
            return 0;
        }
        client.Close();
        gConnected.store(false);
        usleep(100000);
    }
    return -1;
}

bool Send(int mode, int value, bool boolean, int intValue) {
    std::lock_guard<std::mutex> lock(gClientMutex);
    if (!client.connected && connectLocked() != 0) {
        return false;
    }
    if (!sendOnce(mode, value, boolean, intValue)) {
        client.Close();
        gConnected.store(false);
        if (connectLocked() != 0) {
            return false;
        }
        return sendOnce(mode, value, boolean, intValue);
    }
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
    gConnected.store(false);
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
            OBFUSCATE("Toggle_God mode"),
            OBFUSCATE("Toggle_Infinite ammo"),
            OBFUSCATE("Toggle_No recoil"),
            OBFUSCATE("Toggle_No spread"),
            OBFUSCATE("Toggle_Fast reload"),
            OBFUSCATE("Toggle_No fall damage"),
            OBFUSCATE("Toggle_Super jump"),
            OBFUSCATE("SeekBar_Speed_1_50"),
            OBFUSCATE("SeekBar_Damage mult_1_50"),
            OBFUSCATE("SeekBar_Weapon damage_1_50"),
            OBFUSCATE("Toggle_ESP"),
            OBFUSCATE("Toggle_Aimbot"),
            OBFUSCATE("Toggle_Rapid fire"),
            OBFUSCATE("Toggle_Always silenced"),
            OBFUSCATE("Toggle_Auto respawn"),
            OBFUSCATE("Toggle_Fly hack"),
            OBFUSCATE("Toggle_Climb jump"),
            OBFUSCATE("SeekBar_Fly speed_1_20"),
            OBFUSCATE("Toggle_Anti cheat bypass"),
            OBFUSCATE("Toggle_Unlocked skins"),
            OBFUSCATE("Toggle_Underground"),
            OBFUSCATE("Toggle_Auto fire aim"),
            OBFUSCATE("SeekBar_ESP distance_1_500"),
            OBFUSCATE("SeekBar_Aim distance_1_500"),
            OBFUSCATE("SeekBar_Auto fire delay_1_100"),
            OBFUSCATE("SeekBar_Jump mult_1_10"),
            OBFUSCATE("SeekBar_Underground depth_1_30"),
            OBFUSCATE("Spinner_Aim bone_Head,Chest,Pelvis"),
            OBFUSCATE("Toggle_ESP line_TRUE"),
            OBFUSCATE("Toggle_ESP box_TRUE"),
            OBFUSCATE("Toggle_Silent aim 360"),
            OBFUSCATE("Toggle_Silent aim FOV"),
            OBFUSCATE("Toggle_Silent aim LOS"),
            OBFUSCATE("SeekBar_Aim FOV_1_180"),
            OBFUSCATE("SeekBar_Screen radius_30_500"),
            OBFUSCATE("Toggle_ESP name_TRUE"),
            OBFUSCATE("Toggle_ESP health_TRUE"),
            OBFUSCATE("Toggle_ESP weapon_TRUE"),
            OBFUSCATE("Toggle_ESP skeleton"),
            OBFUSCATE("Toggle_ESP distance_TRUE"),
            OBFUSCATE("Toggle_ESP radar"),
            OBFUSCATE("SeekBar_Radar range_20_200"),
            OBFUSCATE("Toggle_Chams"),
            OBFUSCATE("Toggle_Device spoofer"),
            OBFUSCATE("Toggle_ESP arrows"),
            OBFUSCATE("Toggle_ESP outline"),
            OBFUSCATE("Spinner_Line position_Bottom,Middle,Top,Left,Right"),
            OBFUSCATE("Toggle_ESP teammates"),
            OBFUSCATE("Toggle_Aimbot FOV circle"),
            OBFUSCATE("SeekBar_Aim smoothing_1_100"),
            OBFUSCATE("Toggle_Crosshair"),
            OBFUSCATE("Toggle_FPS counter"),
            OBFUSCATE("Toggle_Watermark"),
            OBFUSCATE("SeekBar_Camera FOV_0_120"),
            OBFUSCATE("ColorPicker_ESP box color"),
            OBFUSCATE("ColorPicker_ESP line color"),
            OBFUSCATE("ColorPicker_ESP text color"),
            OBFUSCATE("ColorPicker_ESP skeleton color"),
            OBFUSCATE("SeekBar_ESP thickness_1_5"),
            OBFUSCATE("Toggle_Chams walls_TRUE"),
            OBFUSCATE("Toggle_Chams rainbow"),
            OBFUSCATE("SeekBar_Chams alpha_10_100"),
            OBFUSCATE("ColorPicker_Chams color"),
            OBFUSCATE("Toggle_Chams teammates"),
            OBFUSCATE("Toggle_Rainbow ESP"),
            OBFUSCATE("SeekBar_Rainbow speed_1_10"),
            OBFUSCATE("Toggle_GL chams"),
            OBFUSCATE("Toggle_GL wireframe"),
            OBFUSCATE("Toggle_GL outline"),
            OBFUSCATE("SeekBar_GL width_1_20"),
            OBFUSCATE("Button_GL shader"),
            OBFUSCATE("Toggle_GL dump shaders_TRUE"),
            OBFUSCATE("Spinner_GL style_Off,Flat,Wireframe,Outline,Glow,Filled+wire,Neon,Silhouette,Double outline"),
            OBFUSCATE("Toggle_GL show visible_TRUE"),
            OBFUSCATE("Toggle_GL show behind walls_TRUE"),
            OBFUSCATE("ColorPicker_GL visible color"),
            OBFUSCATE("ColorPicker_GL hidden color"),
            OBFUSCATE("SeekBar_GL alpha_10_100"),
            OBFUSCATE("Toggle_GL rainbow"),
            OBFUSCATE("Toggle_GL pulse"),
            OBFUSCATE("Spinner_Chams style_Auto,Visible,X-Ray,Wall tint,Additive,Glass"),
            OBFUSCATE("ColorPicker_Chams wall color"),
            OBFUSCATE("Toggle_Chams visible pass_TRUE"),
            OBFUSCATE("Toggle_Chams wall pass_TRUE"),
            OBFUSCATE("SeekBar_Chams glow_0_100"),
            OBFUSCATE("SeekBar_Chams distance_1_500"),
            OBFUSCATE("ColorPicker_GL outline color"),
            OBFUSCATE("SeekBar_GL outline width_1_20"),
            OBFUSCATE("Toggle_GL ignore depth"),
            OBFUSCATE("SeekBar_GL rainbow speed_1_20"),
            OBFUSCATE("SeekBar_GL pulse speed_1_20"),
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
             jboolean boolean, jstring) {
    const char *name = featName != nullptr ? env->GetStringUTFChars(featName, nullptr) : "";
    LOGD("feature %d %s value=%d bool=%d", featNum, name, value, boolean);
    if (featName != nullptr) {
        env->ReleaseStringUTFChars(featName, name);
    }
    bool sent = Send(HackMode, featNum, boolean == JNI_TRUE, value);
    LOGD("feature send %d %s", featNum, sent ? "ok" : "fail");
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
