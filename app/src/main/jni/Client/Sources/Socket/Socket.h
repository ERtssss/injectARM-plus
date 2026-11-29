#ifndef INJECTARMPLUS_CLIENT_SOCKET_H
#define INJECTARMPLUS_CLIENT_SOCKET_H

#include <cstddef>
#include <cstdint>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include "protocol.h"

class InjectClientSocket {
public:
    int sockfd = -1;
    bool created = false;
    bool connected = false;

    bool Create();
    bool Connect();

    bool send(const void *data, size_t size);
    size_t receive(void *out, size_t size);
    void Close();

private:
    sockaddr_un addr_{};

    bool sendData(const void *data, size_t size);
    bool recvData(void *out, size_t size);
};

#endif
