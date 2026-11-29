#ifndef INJECTARMPLUS_SERVER_SOCKET_H
#define INJECTARMPLUS_SERVER_SOCKET_H

#include <cstddef>
#include <cstdint>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include "protocol.h"

class InjectServerSocket {
public:
    int listenfd = -1;
    int acceptfd = -1;

    bool Create();
    bool Bind();
    bool Listen();
    bool Accept();

    bool send(const void *data, size_t size);
    size_t receive(void *out, size_t size);
    void CloseClient();
    void Close();

private:
    sockaddr_un addr_{};

    bool sendData(const void *data, size_t size);
    bool recvData(void *out, size_t size);
};

#endif
