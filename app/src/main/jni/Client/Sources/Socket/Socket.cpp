#include "Socket.h"

#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <sys/time.h>

bool InjectClientSocket::Create() {
    sockfd = socket(AF_UNIX, SOCK_STREAM, 0);
    created = sockfd >= 0;
    if (created) {
        int flags = fcntl(sockfd, F_GETFD);
        if (flags >= 0) {
            fcntl(sockfd, F_SETFD, flags | FD_CLOEXEC);
        }
        timeval timeout{};
        timeout.tv_sec = 0;
        timeout.tv_usec = 500000;
        setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
        setsockopt(sockfd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
    }
    return created;
}

bool InjectClientSocket::Connect() {
    if (sockfd < 0) {
        return false;
    }
    memset(&addr_, 0, sizeof(addr_));
    addr_.sun_family = AF_UNIX;
    addr_.sun_path[0] = '\0';
    memcpy(addr_.sun_path + 1, INJECT_SOCKET_NAME, sizeof(INJECT_SOCKET_NAME) - 1);
    socklen_t length = static_cast<socklen_t>(offsetof(sockaddr_un, sun_path) + sizeof(INJECT_SOCKET_NAME));
    int flags = fcntl(sockfd, F_GETFL);
    if (flags >= 0) {
        fcntl(sockfd, F_SETFL, flags | O_NONBLOCK);
    }
    int result = connect(sockfd, reinterpret_cast<sockaddr *>(&addr_), length);
    if (result < 0 && errno == EINPROGRESS) {
        pollfd pfd{};
        pfd.fd = sockfd;
        pfd.events = POLLOUT;
        if (poll(&pfd, 1, 500) > 0) {
            int err = 0;
            socklen_t errLen = sizeof(err);
            if (getsockopt(sockfd, SOL_SOCKET, SO_ERROR, &err, &errLen) == 0 && err == 0) {
                result = 0;
            }
        }
    }
    if (flags >= 0) {
        fcntl(sockfd, F_SETFL, flags);
    }
    if (result < 0) {
        Close();
        return false;
    }
    connected = true;
    return true;
}

bool InjectClientSocket::sendData(const void *data, size_t size) {
    const char *buffer = static_cast<const char *>(data);
    size_t sent = 0;
    while (sent < size) {
        ssize_t result = write(sockfd, buffer + sent, size - sent);
        if (result < 0 && errno == EINTR) {
            continue;
        }
        if (result <= 0) {
            Close();
            return false;
        }
        sent += static_cast<size_t>(result);
    }
    return true;
}

bool InjectClientSocket::recvData(void *out, size_t size) {
    char *buffer = static_cast<char *>(out);
    size_t received = 0;
    while (received < size) {
        ssize_t result = read(sockfd, buffer + received, size - received);
        if (result < 0 && errno == EINTR) {
            continue;
        }
        if (result <= 0) {
            Close();
            return false;
        }
        received += static_cast<size_t>(result);
    }
    return true;
}

bool InjectClientSocket::send(const void *data, size_t size) {
    uint32_t length = htonl(static_cast<uint32_t>(size));
    if (!sendData(&length, sizeof(length))) {
        return false;
    }
    return size == 0 || sendData(data, size);
}

size_t InjectClientSocket::receive(void *out, size_t size) {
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

void InjectClientSocket::Close() {
    connected = false;
    if (sockfd >= 0) {
        close(sockfd);
        sockfd = -1;
    }
}
