#include <string.h>
#include "Commands.h"

// Fast command lookup using first character + length
uint8_t lookupCommand(const String& cmd) {
  int len = cmd.length();
  if (len == 0) return CMD_UNKNOWN;
  char c = cmd.charAt(0);

  if (c == 'S' && cmd == "STOP") return CMD_STOP;
  if (c == 'O' && cmd == "ON") return CMD_ON;
  if (c == 'D' && cmd == "DO") return CMD_DO;
  if (c == 'L' && cmd == "LOOP") return CMD_LOOP;
  if (c == 'U' && cmd == "UNTIL") return CMD_UNTIL;
  if (c == 'D' && cmd == "DATA") return CMD_DATA;
  if (c == 'R' && cmd == "READ") return CMD_READ;
  if (c == 'R' && cmd == "RESTORE") return CMD_RESTORE;
  if (c == 'D' && cmd == "DEF") return CMD_DEF;
  switch (c) {
    case 'R':
      if (len == 3 && cmd == "REM") return CMD_REM;
      if (len == 3 && cmd == "RAD") return CMD_RAD;
      if (len == 9 && cmd == "RANDOMIZE") return CMD_RANDOMIZE;
      if (len == 6 && cmd == "RETURN") return CMD_RETURN;
      break;
    case 'D':
      if (len == 3 && cmd == "DEG") return CMD_DEG;
      if (len == 3 && cmd == "DIM") return CMD_DIM;
      break;
    case 'E':
      if (len == 3 && cmd == "END") return CMD_END;
      break;
    case 'P':
      if (len == 5 && cmd == "PRINT") return CMD_PRINT;
      if (len == 4 && cmd == "PREC") return CMD_PREC;
      break;
    case 'I':
      if (len == 5 && cmd == "INPUT") return CMD_INPUT;
      if (len == 2 && cmd == "IF") return CMD_IF;
      break;
    case 'G':
      if (len == 4 && cmd == "GOTO") return CMD_GOTO;
      if (len == 5 && cmd == "GOSUB") return CMD_GOSUB;
      break;
    case 'F':
      if (len == 3 && cmd == "FOR") return CMD_FOR;
      break;
    case 'N':
      if (len == 4 && cmd == "NEXT") return CMD_NEXT;
      break;
    case 'W':
      if (len == 5 && cmd == "WHILE") return CMD_WHILE;
      if (len == 4 && cmd == "WEND") return CMD_WEND;
      break;
    case 'L':
      if (len == 3 && cmd == "LET") return CMD_LET;
      break;
  }
  return CMD_UNKNOWN;
}

static bool wordChar(char c) {
  return isalnum(static_cast<unsigned char>(c)) || c == '$' || c == '_';
}

int findKeyword(const String& text, const char* keyword, int start) {
  const int size = text.length();
  const int width = strlen(keyword);
  int depth = 0;
  bool quoted = false;
  for (int i = start; i < size; ++i) {
    const char c = text.charAt(i);
    if (c == '"') quoted = !quoted;
    if (quoted) continue;
    if (c == '(') { ++depth; continue; }
    if (c == ')') { if (depth) --depth; continue; }
    if (depth || !wordChar(c)) continue;
    const int first = i;
    while (i + 1 < size && wordChar(text.charAt(i + 1))) ++i;
    if (i - first + 1 != width) continue;
    int k = 0;
    while (k < width && toupper(static_cast<unsigned char>(text.charAt(first + k))) == keyword[k]) ++k;
    if (k == width) return first;
  }
  return -1;
}
