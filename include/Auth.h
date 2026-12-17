#pragma once
#include "BasicConfig.h"

#ifdef YAZEKA_AUTH
bool authorizeInput(String& line);
void expireAuthentication();
constexpr int serialLimit = MAX_INPUT_LENGTH + 10 + 75;
#else
constexpr int serialLimit = MAX_INPUT_LENGTH;
#endif
