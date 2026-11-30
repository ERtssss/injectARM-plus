#include <jni.h>
#include <string>
#include <cstdint>

static const char SYM[] = " !\"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz{|}~";

extern "C" JNIEXPORT jstring JNICALL
Java_com_android_support_CodeGuard_y(JNIEnv* env, jclass, jintArray arr) {
    jsize n = env->GetArrayLength(arr);
    jint* p = env->GetIntArrayElements(arr, nullptr);
    if (p == nullptr) return env->NewStringUTF("");
    std::string out;
    out.reserve(n);
    for (jsize i = 0; i < n; i++) {
        int idx = p[i] & 0xffff;
        if (idx >= 0 && idx < 95) {
            out.push_back((char)(0x20 + idx));
        } else {
            out.push_back((char) idx);
        }
    }
    env->ReleaseIntArrayElements(arr, p, JNI_ABORT);
    jchar* buf = new jchar[out.size()];
    for (size_t i = 0; i < out.size(); i++) buf[i] = (jchar)(unsigned char)out[i];
    jstring r = env->NewString(buf, out.size());
    delete[] buf;
    return r;
}

extern "C" JNIEXPORT jclass JNICALL
Java_com_android_support_CodeGuard_tx(JNIEnv* env, jclass, jstring name) {
    const char* c = env->GetStringUTFChars(name, nullptr);
    std::string n(c);
    for (size_t i = 0; i < n.size(); i++) if (n[i] == '.') n[i] = '/';
    jclass cls = env->FindClass(n.c_str());
    env->ReleaseStringUTFChars(name, c);
    if (cls == nullptr) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        jclass ex = env->FindClass("java/lang/ClassNotFoundException");
        if (ex) {
            env->ThrowNew(ex, n.c_str());
            env->DeleteLocalRef(ex);
        }
    }
    return cls;
}

extern "C" JNIEXPORT void JNICALL
Java_com_android_support_CodeGuard_q9(JNIEnv*, jclass) {}

extern "C" JNIEXPORT void JNICALL
Java_com_android_support_CodeGuard_touch(JNIEnv*, jclass) {}
