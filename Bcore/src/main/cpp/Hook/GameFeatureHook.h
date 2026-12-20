#ifndef INJECTARMPLUS_GAME_FEATURE_HOOK_H
#define INJECTARMPLUS_GAME_FEATURE_HOOK_H

#include <jni.h>

namespace injectarmplus {

void installGameHooks(JavaVM *vm);
void applyFeatureChange(int feature, bool enabled, int value, const char *text = nullptr);
bool getFeatureBool(int feature);

}

#endif
