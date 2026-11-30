#include "Server.h"

#include <atomic>
#include <cstring>
#include <pthread.h>
#include <unistd.h>

#include "Log.h"
#include "Sources/Socket/Socket.h"

namespace {

std::atomic<bool> gStarted(false);
std::atomic<bool> gFeatureStop(false);
std::atomic<bool> gCurrentPackageTarget(false);
InjectServerSocket gServer;

bool isTargetRequest(const Request &request) {
    return strncmp(request.package, INJECT_TARGET_PACKAGE, sizeof(request.package)) == 0;
}

void applyRequest(const Request &request) {
    if (!isTargetRequest(request)) {
        return;
    }
    if (request.Mode == HackMode && request.value == 2) {
        gFeatureStop.store(request.boolean);
    }
}

void *serverThread(void *) {
    if (!gServer.Create() || !gServer.Bind() || !gServer.Listen()) {
        gStarted.store(false);
        return nullptr;
    }

    while (true) {
        if (!gServer.Accept()) {
            usleep(200000);
            continue;
        }

        Request request{};
        size_t length = gServer.receive(&request, sizeof(request));
        if (length == sizeof(request) && isTargetRequest(request)) {
            applyRequest(request);
            Response response{true};
            gServer.send(&response, sizeof(response));
            bool stop = request.Mode == StopMode;
            gServer.CloseClient();
            if (stop) {
                break;
            }
        } else {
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
    gCurrentPackageTarget.store(isTargetPackage(packageName));
}

void startServer() {
    if (!gCurrentPackageTarget.load()) {
        return;
    }
    bool expected = false;
    if (!gStarted.compare_exchange_strong(expected, true)) {
        return;
    }
    pthread_t thread;
    if (pthread_create(&thread, nullptr, serverThread, nullptr) != 0) {
        gStarted.store(false);
        ALOGD("injectarmplus server start failed");
    }
}

bool isFeatureEnabled(int feature) {
    if (!gCurrentPackageTarget.load()) {
        return false;
    }
    if (feature == 2) {
        return gFeatureStop.load();
    }
    return false;
}

void setFeatureEnabled(int feature, bool enabled) {
    if (!gCurrentPackageTarget.load()) {
        return;
    }
    if (feature == 2) {
        gFeatureStop.store(enabled);
    }
}

}
