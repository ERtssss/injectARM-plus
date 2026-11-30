#ifndef INJECTARMPLUS_SERVER_H
#define INJECTARMPLUS_SERVER_H

namespace injectarmplus {

void setTargetPackage(const char *packageName);
bool isTargetPackage(const char *packageName);
void startServer();
bool isFeatureEnabled(int feature);
void setFeatureEnabled(int feature, bool enabled);

}

#endif
