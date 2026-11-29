#ifndef INJECTARMPLUS_PROTOCOL_H
#define INJECTARMPLUS_PROTOCOL_H

#define INJECT_SOCKET_NAME "injectarmplus"
#define INJECT_MAX_PACKET 4096

enum Mode {
    InitMode = -1,
    HackMode = -2,
    StopMode = -3,
};

struct Request {
    int Mode;
    int value;
    bool boolean;
};

struct Response {
    bool Success;
};

#endif
