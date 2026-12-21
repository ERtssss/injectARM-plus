#include "Server.h"

#include <atomic>
#include <cstring>
#include <pthread.h>
#include <unistd.h>

#include "Hook/GameFeatureHook.h"
#include "Log.h"
#include "Sources/Socket/Socket.h"
#include "Utils/FbLog.h"

namespace {

std::atomic<bool> gStarted(false);
std::atomic<bool> gCurrentPackageTarget(false);
InjectServerSocket gServer;

bool isTargetRequest(const Request &request) {
    return strncmp(request.package, INJECT_TARGET_PACKAGE, sizeof(request.package)) == 0;
}

void applyRequest(const Request &request) {
    if (!isTargetRequest(request)) {
        return;
    }
    if (request.Mode == HackMode) {
        injectarmplus::applyFeatureChange(request.value, request.boolean, request.intValue);
    }
}

void *serverThread(void *) {
    if (!gServer.Create()) {
        FBLOG("server create failed");
        gStarted.store(false);
        return nullptr;
    }
    if (!gServer.Bind()) {
        FBLOG("server bind failed");
        gStarted.store(false);
        return nullptr;
    }
    if (!gServer.Listen()) {
        FBLOG("server listen failed");
        gStarted.store(false);
        return nullptr;
    }
    FBLOG("server listening");

    while (true) {
        if (gServer.acceptfd < 0 && !gServer.Accept()) {
            usleep(200000);
            continue;
        }

        Request request{};
        size_t length = gServer.receive(&request, sizeof(request));
        if (length == sizeof(request) && isTargetRequest(request)) {
            FBLOG("server req mode=%d feat=%d val=%d b=%d", request.Mode, request.value, request.intValue, request.boolean ? 1 : 0);
            applyRequest(request);
            Response response{true};
            if (!gServer.send(&response, sizeof(response))) {
                FBLOG("server response failed");
                gServer.CloseClient();
                continue;
            }
            if (request.Mode == StopMode) {
                break;
            }
        } else {
            FBLOG("server bad req len=%zu", length);
            Response response{false};
            gServer.send(&response, sizeof(response));
            gServer.CloseClient();
        }
    }

    gServer.Close();
    gStarted.store(false);
    return nullptr;
}

}

namespace injectarmplus {

bool isTargetPackage(const char *packageName) {
    return packageName != nullptr && strcmp(packageName, INJECT_TARGET_PACKAGE) == 0;
}

void setTargetPackage(const char *packageName) {
    bool target = isTargetPackage(packageName);
    gCurrentPackageTarget.store(target);
    FBLOG("target pkg=%s match=%d", packageName != nullptr ? packageName : "(null)", target ? 1 : 0);
}

void startServer() {
    if (!gCurrentPackageTarget.load()) {
        FBLOG("startServer skipped: not target");
        return;
    }
    bool expected = false;
    if (!gStarted.compare_exchange_strong(expected, true)) {
        return;
    }
    pthread_t thread;
    if (pthread_create(&thread, nullptr, serverThread, nullptr) != 0) {
        gStarted.store(false);
        FBLOG("server thread create failed");
        ALOGD("injectarmplus server start failed");
    } else {
        FBLOG("server thread started");
    }
}

bool isFeatureEnabled(int feature) {
    if (!gCurrentPackageTarget.load()) {
        return false;
    }
    return injectarmplus::getFeatureBool(feature);
}

}
