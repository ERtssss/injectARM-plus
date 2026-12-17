#ifndef INJECTARMPLUS_CLIENT_REQUEST_H
#define INJECTARMPLUS_CLIENT_REQUEST_H

#include "protocol.h"
#include "Socket.h"

bool isSConnected();
bool Send(int mode, int value, bool boolean, int intValue = 0, const char *text = nullptr);
bool SendEspData(char *out, int outSize, int *count);
int startClient();
void stopClient();

#endif
