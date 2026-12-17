#ifndef KUBOOM_COMPAT_LOGGER_H
#define KUBOOM_COMPAT_LOGGER_H

#include "../Utils/FbLog.h"

#ifndef LOGI
#define LOGI(...) FBLOG(__VA_ARGS__)
#endif
#ifndef LOGD
#define LOGD(...) FBLOG(__VA_ARGS__)
#endif
#ifndef LOGW
#define LOGW(...) FBLOG(__VA_ARGS__)
#endif
#ifndef LOGE
#define LOGE(...) FBLOG(__VA_ARGS__)
#endif
#endif
