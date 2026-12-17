#ifndef KUBOOM_COMPAT_JNI_H
#define KUBOOM_COMPAT_JNI_H

#include <jni.h>
#include <string>

namespace kuboom_compat {

inline std::string jstringToStd(JNIEnv *env, jstring value) {
    if (env == nullptr || value == nullptr) {
        return "";
    }
    const char *chars = env->GetStringUTFChars(value, nullptr);
    if (chars == nullptr) {
        return "";
    }
    std::string result(chars);
    env->ReleaseStringUTFChars(value, chars);
    return result;
}

}

#endif
