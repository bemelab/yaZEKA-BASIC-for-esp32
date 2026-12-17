#pragma once
#include <Arduino.h>

extern bool terminalEcho;
bool transferCommand(const String& input);
bool uploading();
void expireTransfer();
