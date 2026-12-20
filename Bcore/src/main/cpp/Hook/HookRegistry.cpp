#include "HookRegistry.h"

#include <mutex>
#include <unordered_map>

namespace injectarmplus {
namespace hookreg {
namespace {

std::mutex gMutex;
std::unordered_map<void *, int> gClaims;

}

bool claimHook(void *address, int owner) {
    if (address == nullptr) {
        return false;
    }
    std::lock_guard<std::mutex> lock(gMutex);
    auto it = gClaims.find(address);
    if (it == gClaims.end()) {
        gClaims.emplace(address, owner);
        return true;
    }
    return it->second == owner;
}

void releaseHook(void *address, int owner) {
    if (address == nullptr) {
        return;
    }
    std::lock_guard<std::mutex> lock(gMutex);
    auto it = gClaims.find(address);
    if (it != gClaims.end() && it->second == owner) {
        gClaims.erase(it);
    }
}

bool isClaimed(void *address) {
    if (address == nullptr) {
        return false;
    }
    std::lock_guard<std::mutex> lock(gMutex);
    return gClaims.find(address) != gClaims.end();
}

}
}
