#include <jni.h>
#include <cstdio>
#include <cstring>
#include <unistd.h>

#include "Includes/Logger.h"
#include "Includes/obfuscate.h"
#include "Client/includes/Setup.h"
#include "Client/includes/Menu.h"
#include "Client/Sources/Socket/Socket.h"
#include "Client/Sources/Socket/request.h"

static InjectClientSocket client;

bool isSConnected() {
    return client.connected;
}

bool Send(int mode, int value, bool boolean, int intValue) {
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

int startClient() {
    for (int attempt = 0; attempt < 100; attempt++) {
        client = InjectClientSocket();
        if (client.Create() && client.Connect() && Send(InitMode, 0, false)) {
            return 0;
        }
        client.Close();
        usleep(100000);
    }
    return -1;
}

void stopClient() {
    if (client.connected) {
        Send(StopMode, 0, false);
    }
    client.Close();
}

jboolean JNICALL MenuIsConnected(JNIEnv *, jobject) {
    return isSConnected() ? JNI_TRUE : JNI_FALSE;
}

void JNICALL MenuInitServer(JNIEnv *, jobject) {
    startClient();
}

jstring JNICALL MenuDiag(JNIEnv *env, jobject) {
    bool il2cpp = findLibraryInMaps("libil2cpp.so");
    bool unity = findLibraryInMaps("libunity.so");
    char buffer[256];
    snprintf(buffer, sizeof(buffer), "il2cpp:%d unity:%d sock:%d", il2cpp ? 1 : 0, unity ? 1 : 0, client.connected ? 1 : 0);
    return env->NewStringUTF(buffer);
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
    Send(HackMode, featNum, boolean == JNI_TRUE, value);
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
