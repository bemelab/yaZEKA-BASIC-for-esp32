#pragma once

#include <Arduino.h>
#include "BasicConfig.h"

enum ProgramState { IDLE, RUNNING, AWAIT_INPUT };

// A negative offset resumes on the next numbered line. Otherwise end is
// exclusive, so a resumed THEN branch cannot fall through into ELSE.
struct Continuation {
  int line;
  int offset;
  int end;
  bool branch;
};

extern Continuation afterStatement;
extern Continuation pendingInput;
extern Continuation resumePosition;
void resumeAt(Continuation position);

struct ForLoopState {
  String varName;
  double endValue;
  double stepValue;
  double origin;
  double steps;
  Continuation body;
  int8_t counterIndex;
  bool integral;
};

struct WhileLoopState {
  Continuation condition;
};

extern String programLines[MAX_PROGRAM_LINES];
extern int    lineNumbers[MAX_PROGRAM_LINES];
extern int    programSize;
extern ProgramState programState;
extern int pc;
extern bool jumped;
extern String awaitingInputVarName;
extern int printPrecision;
struct CallFrame {
  Continuation resume;
  int8_t forTop;
  int8_t whileTop;
};
extern CallFrame gosubStack[MAX_GOSUB_DEPTH];
extern int gosubStackPtr;
extern ForLoopState forLoopStack[MAX_LOOP_DEPTH];
extern int forLoopStackPtr;
extern WhileLoopState whileLoopStack[MAX_LOOP_DEPTH];
extern int whileLoopStackPtr;

bool setPrecision(const String& text);
int parseLineNumber(const String& text);
int findLineIndex(int lineNum);
void storeLine(String line, bool echo = false);
void releaseText(String& text);
void newProgram();
void listProgram();
void startProgram();
void breakProgram();

bool checkStackSpace(int top, int capacity, const char* command);

extern bool runtimeFailed;
void runtimeError(const char* message);
