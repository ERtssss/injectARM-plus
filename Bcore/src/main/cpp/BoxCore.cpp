



#include "BoxCore.h"
#include "Log.h"
#include "IO.h"
#include <jni.h>
#include <JniHook/JniHook.h>
#include <Hook/VMClassLoaderHook.h>
#include <Hook/UnixFileSystemHook.h>
#include <Hook/FileSystemHook.h>
#include <Hook/BinderHook.h>
#include <Hook/DexFileHook.h>
#include <Hook/RuntimeHook.h>
#include "Utils/HexDump.h"
#include "Utils/VirtualSpoof.h"
#include "hidden_api.h"
#include "Server/Server.h"
#include "Hook/GameFeatureHook.h"
#include "Utils/FbLog.h"

struct {
    JavaVM *vm;
    jclass NativeCoreClass;
    jmethodID getCallingUidId;
    jmethodID redirectPathString;
    jmethodID redirectPathFile;
    jmethodID loadEmptyDex;
    jmethodID loadEmptyDexL;
    int api_level;
} VMEnv;


JNIEnv *getEnv() {
    JNIEnv *env;
    VMEnv.vm->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6);
    return env;
}

JNIEnv *ensureEnvCreated() {
    JNIEnv *env = getEnv();
    if (env == NULL) {
        VMEnv.vm->AttachCurrentThread(&env, NULL);
    }
    return env;
}

int BoxCore::getCallingUid(JNIEnv *env, int orig) {
    env = ensureEnvCreated();
    return env->CallStaticIntMethod(VMEnv.NativeCoreClass, VMEnv.getCallingUidId, orig);
}

jstring BoxCore::redirectPathString(JNIEnv *env, jstring path) {
    env = ensureEnvCreated();
    return (jstring) env->CallStaticObjectMethod(VMEnv.NativeCoreClass, VMEnv.redirectPathString, path);
}

jobject BoxCore::redirectPathFile(JNIEnv *env, jobject path) {
    env = ensureEnvCreated();
    return env->CallStaticObjectMethod(VMEnv.NativeCoreClass, VMEnv.redirectPathFile, path);
}

jlongArray BoxCore::loadEmptyDex(JNIEnv *env) {
    env = ensureEnvCreated();
    return (jlongArray) env->CallStaticObjectMethod(VMEnv.NativeCoreClass, VMEnv.loadEmptyDex);
}

int BoxCore::getApiLevel() {
    return VMEnv.api_level;
}

JavaVM *BoxCore::getJavaVM() {
    return VMEnv.vm;
}

void nativeHook(JNIEnv *env) {
    BaseHook::init(env);
    UnixFileSystemHook::init(env);
    FileSystemHook::init();
    VMClassLoaderHook::init(env);

    BinderHook::init(env);
    DexFileHook::init(env);
}

void hideXposed(JNIEnv *env, jclass clazz) {
    ALOGD("set hideXposed");
    VMClassLoaderHook::hideXposed();
}

void init(JNIEnv *env, jobject clazz, jint api_level, jstring package_name) {
    ALOGD("NativeCore init.");
    FBLOG("BoxCore.init api=%d", api_level);
    VMEnv.api_level = api_level;
    const char *c_package_name = package_name != nullptr
                                 ? env->GetStringUTFChars(package_name, JNI_FALSE)
                                 : nullptr;
    if (c_package_name != nullptr) {
        FBLOG("BoxCore.init pkg=%s", c_package_name);
        injectarmplus::setTargetPackage(c_package_name);
    } else {
        FBLOG("BoxCore.init pkg=null");
    }
    JavaVM *vm = nullptr;
    env->GetJavaVM(&vm);
    if (c_package_name != nullptr && injectarmplus::isTargetPackage(c_package_name)) {
        FBLOG("BoxCore.init target matched, install hooks");
        injectarmplus::installGameHooks(vm);
    }
    if (package_name != nullptr) {
        env->ReleaseStringUTFChars(package_name, c_package_name);
    }
    VMEnv.NativeCoreClass = (jclass) env->NewGlobalRef(env->FindClass(VMCORE_CLASS));
    VMEnv.getCallingUidId = env->GetStaticMethodID(VMEnv.NativeCoreClass, "getCallingUid", "(I)I");
    VMEnv.redirectPathString = env->GetStaticMethodID(VMEnv.NativeCoreClass, "redirectPath",
                                                      "(Ljava/lang/String;)Ljava/lang/String;");
    VMEnv.redirectPathFile = env->GetStaticMethodID(VMEnv.NativeCoreClass, "redirectPath",
                                                    "(Ljava/io/File;)Ljava/io/File;");
    VMEnv.loadEmptyDex = env->GetStaticMethodID(VMEnv.NativeCoreClass, "loadEmptyDex",
                                                "()[J");

    JniHook::InitJniHook(env, api_level);
    injectarmplus::startServer();
    FBLOG("BoxCore.init startServer called");
}

void addIORule(JNIEnv *env, jclass clazz, jstring target_path,
               jstring relocate_path) {
    ALOGD("set addIORule");
    IO::addRule(env->GetStringUTFChars(target_path, JNI_FALSE),
                env->GetStringUTFChars(relocate_path, JNI_FALSE));
}

void enableIO(JNIEnv *env, jclass clazz) {
    ALOGD("set enableIO");
    IO::init(env);
    nativeHook(env);
}

bool disableHiddenApi(JNIEnv *env, jclass clazz) {
    ALOGD("set disableHiddenApi");
    if(!disable_hidden_api(env)){
        ALOGD("set disableHiddenApi Fail!!!");
        return false;
    }
    return true;
}

bool disableResourceLoading(JNIEnv *env, jclass clazz) {
    ALOGD("set disableResourceLoading");
    if(!disable_resource_loading()){
        ALOGD("set disableResourceLoading Fail!!!");
        return false;
    }
    return true;
}

void setDeviceSpoof(JNIEnv *env, jclass clazz,
                    jstring manufacturer,
                    jstring brand,
                    jstring model,
                    jstring device,
                    jstring product,
                    jstring fingerprint,
                    jstring serial) {
    const char *c_manufacturer = manufacturer ? env->GetStringUTFChars(manufacturer, JNI_FALSE) : nullptr;
    const char *c_brand = brand ? env->GetStringUTFChars(brand, JNI_FALSE) : nullptr;
    const char *c_model = model ? env->GetStringUTFChars(model, JNI_FALSE) : nullptr;
    const char *c_device = device ? env->GetStringUTFChars(device, JNI_FALSE) : nullptr;
    const char *c_product = product ? env->GetStringUTFChars(product, JNI_FALSE) : nullptr;
    const char *c_fingerprint = fingerprint ? env->GetStringUTFChars(fingerprint, JNI_FALSE) : nullptr;
    const char *c_serial = serial ? env->GetStringUTFChars(serial, JNI_FALSE) : nullptr;

    setDeviceSpoofValues(c_manufacturer, c_brand, c_model, c_device, c_product, c_fingerprint, c_serial);

    if (manufacturer) env->ReleaseStringUTFChars(manufacturer, c_manufacturer);
    if (brand) env->ReleaseStringUTFChars(brand, c_brand);
    if (model) env->ReleaseStringUTFChars(model, c_model);
    if (device) env->ReleaseStringUTFChars(device, c_device);
    if (product) env->ReleaseStringUTFChars(product, c_product);
    if (fingerprint) env->ReleaseStringUTFChars(fingerprint, c_fingerprint);
    if (serial) env->ReleaseStringUTFChars(serial, c_serial);
}

bool isFeatureEnabled(JNIEnv *, jclass, jint feature) {
    return injectarmplus::isFeatureEnabled(feature);
}

jstring getGlShaders(JNIEnv *env, jclass) {
    std::string shaders = injectarmplus::getGlShaders();
    return env->NewStringUTF(shaders.c_str());
}

jstring getLogs(JNIEnv *env, jclass) {
    std::string logs = fblog::dump();
    if (logs.empty()) {
        logs = "(no logs)";
    }
    return env->NewStringUTF(logs.c_str());
}

static JNINativeMethod gMethods[] = {
        {"disableHiddenApi", "()Z",                               (void *) disableHiddenApi},
        {"disableResourceLoading", "()Z",                         (void *) disableResourceLoading},
        {"hideXposed", "()V",                                     (void *) hideXposed},
        {"addIORule",  "(Ljava/lang/String;Ljava/lang/String;)V", (void *) addIORule},
        {"enableIO",   "()V",                                     (void *) enableIO},
        {"init",       "(ILjava/lang/String;)V",                  (void *) init},
        {"setDeviceSpoof", "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)V", (void *) setDeviceSpoof},
        {"isFeatureEnabled", "(I)Z",                              (void *) isFeatureEnabled},
        {"getLogs",    "()Ljava/lang/String;",                    (void *) getLogs},
        {"getGlShaders", "()Ljava/lang/String;",                  (void *) getGlShaders},
};

int registerNativeMethods(JNIEnv *env, const char *className,
                          JNINativeMethod *gMethods, int numMethods) {
    jclass clazz;
    clazz = env->FindClass(className);
    if (clazz == nullptr) {
        return JNI_FALSE;
    }
    if (env->RegisterNatives(clazz, gMethods, numMethods) < 0) {
        return JNI_FALSE;
    }
    return JNI_TRUE;
}

int registerNatives(JNIEnv *env) {
    if (!registerNativeMethods(env, VMCORE_CLASS, gMethods,
                               sizeof(gMethods) / sizeof(gMethods[0])))
        return JNI_FALSE;
    return JNI_TRUE;
}

void registerMethod(JNIEnv *jenv) {
    registerNatives(jenv);
}

JNIEXPORT jint JNI_OnLoad(JavaVM *vm, void *reserved) {
    JNIEnv *env;
    VMEnv.vm = vm;
    if (vm->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6) != JNI_OK) {
        return JNI_EVERSION;
    }
    registerMethod(env);
    return JNI_VERSION_1_6;
}
