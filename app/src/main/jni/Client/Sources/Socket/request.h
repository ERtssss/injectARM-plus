#ifndef INJECTARMPLUS_CLIENT_REQUEST_H
#define INJECTARMPLUS_CLIENT_REQUEST_H

#include "protocol.h"
#include "Socket.h"

bool isSConnected();
bool Send(int mode, int value, bool boolean);
int startClient();
void stopClient();

#endif
