#include "Socket.h"

#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <fcntl.h>

bool InjectServerSocket::Create() {
    listenfd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (listenfd < 0) {
        return false;
    }
    int flags = fcntl(listenfd, F_GETFD);
    if (flags >= 0) {
        fcntl(listenfd, F_SETFD, flags | FD_CLOEXEC);
    }
    return true;
}

bool InjectServerSocket::Bind() {
    if (listenfd < 0) {
        return false;
    }
    memset(&addr_, 0, sizeof(addr_));
    addr_.sun_family = AF_UNIX;
    addr_.sun_path[0] = '\0';
    memcpy(addr_.sun_path + 1, INJECT_SOCKET_NAME, sizeof(INJECT_SOCKET_NAME) - 1);
    socklen_t length = static_cast<socklen_t>(offsetof(sockaddr_un, sun_path) + sizeof(INJECT_SOCKET_NAME));
    if (bind(listenfd, reinterpret_cast<sockaddr *>(&addr_), length) < 0) {
        Close();
        return false;
    }
    return true;
}

bool InjectServerSocket::Listen() {
    if (listen(listenfd, 8) < 0) {
        Close();
        return false;
    }
    return true;
}

bool InjectServerSocket::Accept() {
    acceptfd = accept(listenfd, nullptr, nullptr);
    return acceptfd >= 0;
}

bool InjectServerSocket::sendData(const void *data, size_t size) {
    const char *buffer = static_cast<const char *>(data);
    size_t sent = 0;
    while (sent < size) {
        ssize_t result = write(acceptfd, buffer + sent, size - sent);
        if (result < 0 && errno == EINTR) {
            continue;
        }
        if (result <= 0) {
            return false;
        }
        sent += static_cast<size_t>(result);
    }
    return true;
}

bool InjectServerSocket::recvData(void *out, size_t size) {
    char *buffer = static_cast<char *>(out);
    size_t received = 0;
    while (received < size) {
        ssize_t result = read(acceptfd, buffer + received, size - received);
        if (result < 0 && errno == EINTR) {
            continue;
        }
        if (result <= 0) {
            return false;
        }
        received += static_cast<size_t>(result);
    }
    return true;
}

bool InjectServerSocket::send(const void *data, size_t size) {
    uint32_t length = htonl(static_cast<uint32_t>(size));
    if (!sendData(&length, sizeof(length))) {
        return false;
    }
    return size == 0 || sendData(data, size);
}

size_t InjectServerSocket::receive(void *out, size_t size) {
    uint32_t length = 0;
    if (!recvData(&length, sizeof(length))) {
        return 0;
    }
    length = ntohl(length);
    if (length == 0 || length > INJECT_MAX_PACKET || length > size) {
        return 0;
    }
    if (!recvData(out, length)) {
        return 0;
    }
    return length;
}

void InjectServerSocket::CloseClient() {
    if (acceptfd >= 0) {
        close(acceptfd);
        acceptfd = -1;
    }
}

void InjectServerSocket::Close() {
    CloseClient();
    if (listenfd >= 0) {
        close(listenfd);
        listenfd = -1;
    }
}
