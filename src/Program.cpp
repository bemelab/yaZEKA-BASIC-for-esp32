#include "Execution.h"
#include "Program.h"
#include <limits.h>
#include <utility>
#include "Variables.h"
#include "Expressions.h"

String programLines[MAX_PROGRAM_LINES];
int    lineNumbers[MAX_PROGRAM_LINES];
int    programSize = 0;
ProgramState programState = IDLE;
int pc = 0;
bool jumped = false;  // Global flag for jump detection
String awaitingInputVarName = "";
int printPrecision = 6;
CallFrame gosubStack[MAX_GOSUB_DEPTH];
int gosubStackPtr = -1;
ForLoopState forLoopStack[MAX_LOOP_DEPTH];
int forLoopStackPtr = -1;
WhileLoopState whileLoopStack[MAX_LOOP_DEPTH];
int whileLoopStackPtr = -1;

// Program lines stay sorted after every insertion and deletion.
static int lowerBound(int lineNum) {
  int lo = 0, hi = programSize;
  while (lo < hi) {
    const int mid = lo + (hi - lo) / 2;
    if (lineNumbers[mid] < lineNum) lo = mid + 1;
    else hi = mid;
  }
  return lo;
}

int findLineIndex(int lineNum) {
  if (programSize && lineNumbers[0] == lineNum) return 0;
  const int pos = lowerBound(lineNum);
  return pos < programSize && lineNumbers[pos] == lineNum ? pos : -1;
}

bool setPrecision(const String& text) {
  int value = 0;
  for (int i = 0; i < (int)text.length(); ++i) {
    char c = text.charAt(i);
    if (c < '0' || c > '9') {
      runtimeError("Invalid precision");
      return false;
    }
    value = value * 10 + (c - '0');
    if (value > 15) {
      runtimeError("Invalid precision");
      return false;
    }
  }
  if (!text.length()) {
    runtimeError("Invalid precision");
    return false;
  }
  printPrecision = value;
  return true;
}

int parseLineNumber(const String& text) {
  int value = 0;
  for (int i = 0; i < (int)text.length(); ++i) {
    char c = text.charAt(i);
    if (c < '0' || c > '9' || value > (INT_MAX - (c - '0')) / 10) {
      runtimeError("Invalid line number");
      return 0;
    }
    value = value * 10 + (c - '0');
  }
  if (!value) runtimeError("Invalid line number");
  return value;
}

void storeLine(String line, bool echo) {
  // All saved continuations reference positions in this listing.
  if (programState != IDLE) {
    Serial.println("Use BREAK before editing");
    return;
  }
  line.trim();
  int spacePos = line.indexOf(' ');
  if (spacePos < 0) spacePos = line.length();
  const int lineNum = parseLineNumber(line.substring(0, spacePos));
  if (!lineNum) return;

  // Stage the complete statement before changing the sorted listing.
  int start = spacePos;
  while (start < (int)line.length() && isspace(line.charAt(start))) ++start;
  String code;
  const size_t length = line.length() - start;
  if (length && !code.reserve(length)) {
    runtimeError("Out of memory");
    return;
  }
  for (int i = start; i < (int)line.length(); ++i) code += line.charAt(i);
  if (code.length() != length) {
    runtimeError("Out of memory");
    return;
  }

  const int existingIndex = lowerBound(lineNum);

  if (existingIndex < programSize && lineNumbers[existingIndex] == lineNum) {
    if (code.length() == 0) {
      // Delete line
      programSize--;
      for (int i = existingIndex; i < programSize; i++) {
        lineNumbers[i] = lineNumbers[i + 1];
        programLines[i] = std::move(programLines[i + 1]);
      }
      releaseText(programLines[programSize]);
      if (echo) {
        Serial.print(lineNum);
        Serial.println(" deleted");
      }
    } else {
      // Update line
      programLines[existingIndex] = std::move(code);
      if (echo) {
        Serial.println(line);
      }
    }
  } else {
    if (code.length() == 0) return;
    if (programSize >= MAX_PROGRAM_LINES) {
      runtimeError("Program memory full!");
      return;
    }

    const int insertPos = existingIndex;

    for (int i = programSize; i > insertPos; i--) {
      lineNumbers[i] = lineNumbers[i - 1];
      programLines[i] = std::move(programLines[i - 1]);
    }

    lineNumbers[insertPos] = lineNum;
    programLines[insertPos] = std::move(code);
    programSize++;

    // Echo the stored line
    if (echo) {
      Serial.println(line);
    }
  }
}

Continuation afterStatement = {};
Continuation pendingInput = {};
Continuation resumePosition = {};

void resumeAt(Continuation position) {
  pc = position.line;
  if (position.offset < 0) {
    ++pc;
    resumePosition = {};
  } else {
    resumePosition = position;
  }
  jumped = true;
}

static void resetExecution() {
  pendingInput = {};
  resumePosition = {};
  afterStatement = {};
  jumped = false;
  programState = IDLE;
  awaitingInputVarName = "";
  forLoopStackPtr = whileLoopStackPtr = gosubStackPtr = -1;
}

void releaseText(String& text) {
#ifdef ARDUINO_ARCH_ESP32
  // Arduino-ESP32 retains capacity on assignment of an empty string.
  // The null C-string overload frees the buffer and resets the object.
  text = static_cast<const char*>(nullptr);
#else
  String().swap(text);
#endif
}

void newProgram() {
  clearPreparedLines();
  runtimeFailed = false;
  for (int i = 0; i < programSize; ++i) releaseText(programLines[i]);
  programSize = 0;
  clearVariables();
  resetExecution();
  clearExprCache();
  Serial.println("OK");
}

void listProgram() {
  for (int i = 0; i < programSize; i++) {
    Serial.print(lineNumbers[i]);
    Serial.print(" ");
    Serial.println(programLines[i]);
  }
}

void startProgram() {
  clearPreparedLines();
  runtimeFailed = false;
  if (programSize > 0) {
    resetExecution();
    pc = 0;
    programState = RUNNING;
  }
}

void breakProgram() {
  resetExecution();
  Serial.println("\n*** BREAK ***");
}

bool checkStackSpace(int top, int capacity, const char* command) {
  if (top < capacity - 1) return true;

  runtimeFailed = true;
  Serial.print(command);
  Serial.print(" stack overflow at line ");
  Serial.println(lineNumbers[pc]);
  resetExecution();
  return false;
}

bool runtimeFailed = false;

void runtimeError(const char* message) {
  if (runtimeFailed) return;
  runtimeFailed = true;
  Serial.print(message);
  if (programState != IDLE && pc >= 0 && pc < programSize) {
    Serial.print(" at line ");
    Serial.print(lineNumbers[pc]);
  }
  Serial.println();
  programState = IDLE;
}
