#ifndef INJECTARMPLUS_HOOK_REGISTRY_H
#define INJECTARMPLUS_HOOK_REGISTRY_H

namespace injectarmplus {
namespace hookreg {

enum Owner : int {
    OwnerLegacy = 1,
    OwnerReference = 2,
};

bool claimHook(void *address, int owner);
void releaseHook(void *address, int owner);
bool isClaimed(void *address);

}
}

#endif
