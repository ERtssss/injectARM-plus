#ifndef INJECTARMPLUS_KUBOOM_REFERENCE_H
#define INJECTARMPLUS_KUBOOM_REFERENCE_H

#include <jni.h>

#include <string>
#include <vector>

namespace injectarmplus {
namespace kuboomref {

void start(JavaVM *vm);
void applyFeatureChange(int feature, bool enabled, int value, const std::string &text);
bool getFeatureBool(int feature);
std::vector<std::string> getEspData();
int mapFeature(int feature);
bool isReady();

}
}

#endif
