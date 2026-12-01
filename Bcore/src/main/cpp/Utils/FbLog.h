#ifndef FBLOG_H
#define FBLOG_H

#include <android/log.h>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>

namespace fblog {
inline std::mutex gMutex;
inline char gBuf[4096];
inline size_t gPos = 0;
inline bool gWrapped = false;

inline void append(const char *fmt, ...) {
    char line[256];
    va_list args;
    va_start(args, fmt);
    vsnprintf(line, sizeof(line), fmt, args);
    va_end(args);
    __android_log_print(ANDROID_LOG_DEBUG, "InjectLog", "%s", line);
    std::lock_guard<std::mutex> lock(gMutex);
    size_t len = strlen(line);
    for (size_t i = 0; i < len; ++i) {
        gBuf[gPos] = line[i];
        gPos = (gPos + 1) % sizeof(gBuf);
        if (gPos == 0) gWrapped = true;
    }
    char nl = '\n';
    gBuf[gPos] = nl;
    gPos = (gPos + 1) % sizeof(gBuf);
    if (gPos == 0) gWrapped = true;
}

inline std::string dump() {
    std::lock_guard<std::mutex> lock(gMutex);
    std::string out;
    if (gWrapped) {
        out.append(gBuf + gPos, sizeof(gBuf) - gPos);
    }
    out.append(gBuf, gPos);
    if (out.size() > 3800) {
        out = out.substr(out.size() - 3800);
    }
    return out;
}
}

#define FBLOG(...) fblog::append(__VA_ARGS__)
#endif
