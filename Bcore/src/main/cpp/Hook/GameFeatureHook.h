#ifndef INJECTARMPLUS_GAME_FEATURE_HOOK_H
#define INJECTARMPLUS_GAME_FEATURE_HOOK_H

#include <jni.h>
#include <string>

namespace injectarmplus {

void installGameHooks(JavaVM *vm);
void applyFeatureChange(int feature, bool enabled, int value);
bool getFeatureBool(int feature);
std::string getGlShaders();

}

#endif
