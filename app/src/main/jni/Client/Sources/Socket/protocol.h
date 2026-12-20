#ifndef INJECTARMPLUS_PROTOCOL_H
#define INJECTARMPLUS_PROTOCOL_H

#define INJECT_SOCKET_NAME "injectarmplus"
#define INJECT_MAX_PACKET 4096
#define INJECT_TARGET_PACKAGE "com.Nobodyshot.kuboom"
#define INJECT_PACKAGE_MAX 64
#define INJECT_TEXT_MAX 128
#define INJECT_ESP_DATA_MAX 3072

enum Mode {
    InitMode = -1,
    HackMode = -2,
    StopMode = -3,
    EspDataMode = -4,
};

struct Request {
    int Mode;
    int value;
    bool boolean;
    int intValue;
    char package[INJECT_PACKAGE_MAX];
    char text[INJECT_TEXT_MAX];
};

struct Response {
    bool Success;
    int count;
    char data[INJECT_ESP_DATA_MAX];
};

#endif
