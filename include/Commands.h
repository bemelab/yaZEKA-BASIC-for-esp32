#pragma once

#include <Arduino.h>

// =================================================================
// COMMAND TOKENS - for faster string comparison
// =================================================================
#define CMD_UNKNOWN   0
#define CMD_REM       1
#define CMD_RAD       2
#define CMD_DEG       3
#define CMD_RANDOMIZE 4
#define CMD_END       5
#define CMD_PRINT     6
#define CMD_INPUT     7
#define CMD_GOTO      8
#define CMD_PREC      9
#define CMD_DIM       10
#define CMD_IF        11
#define CMD_FOR       12
#define CMD_NEXT      13
#define CMD_WHILE     14
#define CMD_WEND      15
#define CMD_GOSUB     16
#define CMD_RETURN    17
#define CMD_LET       18

uint8_t lookupCommand(const String& cmd);

// Find a complete keyword outside quoted text and nested expressions.
int findKeyword(const String& text, const char* keyword, int start = 0);
