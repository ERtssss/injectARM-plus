#include "Server.h"

#include <atomic>
#include <pthread.h>
#include <unistd.h>

#include "Log.h"
#include "Sources/Socket/Socket.h"

namespace {

std::atomic<bool> gStarted(false);
std::atomic<bool> gFeatureStop(false);
InjectServerSocket gServer;

void applyRequest(const Request &request) {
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
        if (length == sizeof(request)) {
            applyRequest(request);
            Response response{true};
            gServer.send(&response, sizeof(response));
            bool stop = request.Mode == StopMode;
            gServer.CloseClient();
            if (stop) {
                break;
            }
        } else {
            gServer.CloseClient();
        }
    }

    gServer.Close();
    gStarted.store(false);
    return nullptr;
}

}

namespace injectarmplus {

void startServer() {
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
    if (feature == 2) {
        return gFeatureStop.load();
    }
    return false;
}

}
