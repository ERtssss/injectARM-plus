#ifndef INJECTARMPLUS_SETUP_H
#define INJECTARMPLUS_SETUP_H

#include <sstream>

#include "Client/includes/Menu.h"
#include "Client/includes/get_device_api_level_inlines.h"

void Toast(JNIEnv *env, jobject ctx, const char *text, int length) {
    jstring message = env->NewStringUTF(text);
    jclass toastClass = env->FindClass(OBFUSCATE("android/widget/Toast"));
    jmethodID makeText = env->GetStaticMethodID(toastClass, OBFUSCATE("makeText"),
                                                OBFUSCATE("(Landroid/content/Context;Ljava/lang/CharSequence;I)Landroid/widget/Toast;"));
    jobject toast = env->CallStaticObjectMethod(toastClass, makeText, ctx, message, length);
    jmethodID show = env->GetMethodID(toastClass, OBFUSCATE("show"), OBFUSCATE("()V"));
    env->CallVoidMethod(toast, show);
}

void startActivityPermission(JNIEnv *env, jobject ctx) {
    jclass contextClass = env->GetObjectClass(ctx);
    jmethodID getPackageName = env->GetMethodID(contextClass, OBFUSCATE("getPackageName"),
                                                 OBFUSCATE("()Ljava/lang/String;"));
    jstring packageName = static_cast<jstring>(env->CallObjectMethod(ctx, getPackageName));
    const char *pkg = env->GetStringUTFChars(packageName, nullptr);

    std::stringstream uri;
    uri << OBFUSCATE("package:") << pkg;

    jclass uriClass = env->FindClass(OBFUSCATE("android/net/Uri"));
    jmethodID parse = env->GetStaticMethodID(uriClass, OBFUSCATE("parse"),
                                             OBFUSCATE("(Ljava/lang/String;)Landroid/net/Uri;"));
    jobject parsed = env->CallStaticObjectMethod(uriClass, parse, env->NewStringUTF(uri.str().c_str()));

    jclass intentClass = env->FindClass(OBFUSCATE("android/content/Intent"));
    jmethodID constructor = env->GetMethodID(intentClass, OBFUSCATE("<init>"),
                                             OBFUSCATE("(Ljava/lang/String;Landroid/net/Uri;)V"));
    jobject intent = env->NewObject(intentClass, constructor,
                                    env->NewStringUTF(OBFUSCATE("android.settings.action.MANAGE_OVERLAY_PERMISSION")),
                                    parsed);
    jmethodID startActivity = env->GetMethodID(contextClass, OBFUSCATE("startActivity"),
                                               OBFUSCATE("(Landroid/content/Intent;)V"));
    env->CallVoidMethod(ctx, startActivity, intent);
    env->ReleaseStringUTFChars(packageName, pkg);
}

void startService(JNIEnv *env, jobject ctx) {
    jclass contextClass = env->GetObjectClass(ctx);
    jclass intentClass = env->FindClass(OBFUSCATE("android/content/Intent"));
    jclass serviceClass = env->FindClass(OBFUSCATE("com/android/support/Launcher"));
    jmethodID constructor = env->GetMethodID(intentClass, OBFUSCATE("<init>"),
                                             OBFUSCATE("(Landroid/content/Context;Ljava/lang/Class;)V"));
    jobject intent = env->NewObject(intentClass, constructor, ctx, serviceClass);
    jmethodID startServiceMethod = env->GetMethodID(contextClass, OBFUSCATE("startService"),
                                                    OBFUSCATE("(Landroid/content/Intent;)Landroid/content/ComponentName;"));
    env->CallObjectMethod(ctx, startServiceMethod, intent);
}

void CheckOverlayPermission(JNIEnv *env, jclass, jobject ctx) {
    LOGI("injectarmplus overlay check");
    if (api_level() >= 23) {
        jclass settingsClass = env->FindClass(OBFUSCATE("android/provider/Settings"));
        jmethodID canDraw = env->GetStaticMethodID(settingsClass, OBFUSCATE("canDrawOverlays"),
                                                   OBFUSCATE("(Landroid/content/Context;)Z"));
        if (!env->CallStaticBooleanMethod(settingsClass, canDraw, ctx)) {
            Toast(env, ctx, OBFUSCATE("Overlay permission is required for the mod menu"), 1);
            startActivityPermission(env, ctx);
            return;
        }
    }
    startService(env, ctx);
}

void Init(JNIEnv *env, jobject, jobject ctx, jobject title, jobject subtitle) {
    setText(env, title, OBFUSCATE("<b>injectARM+ Mod Menu</b>"));
    setText(env, subtitle, OBFUSCATE("<b><font color='green'>injectARM+</font> | Blacks BlackBox core</b>"));
    Toast(env, ctx, OBFUSCATE("injectARM+ connected"), 0);
    initValid = true;
}

#endif
