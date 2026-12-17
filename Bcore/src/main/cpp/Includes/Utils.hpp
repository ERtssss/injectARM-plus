#ifndef KUBOOM_COMPAT_UTILS_H
#define KUBOOM_COMPAT_UTILS_H

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>

namespace kuboom_compat {

inline bool isLibraryLoaded(const char *name) {
    if (name == nullptr) {
        return false;
    }
    FILE *maps = fopen("/proc/self/maps", "r");
    if (maps == nullptr) {
        return false;
    }
    char line[512];
    bool found = false;
    while (fgets(line, sizeof(line), maps) != nullptr) {
        if (strstr(line, name) != nullptr) {
            found = true;
            break;
        }
    }
    fclose(maps);
    return found;
}

}

using kuboom_compat::isLibraryLoaded;

#endif
