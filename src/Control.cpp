#include "Language.h"
#include "Execution.h"
#include "Expressions.h"
#include "Commands.h"
#include <cmath>

bool paused = false;
static Continuation stopped;
int8_t doTop = -1;
Continuation doStack[MAX_LOOP_DEPTH];

void resetLanguage() {
  paused = false;
  doTop = -1;
  resetData(0);
  resetFunctions();
}

void continueProgram() {
  if (!paused) return runtimeError("Cannot continue");
  paused = false;
  programState = RUNNING;
  resumeAt(stopped);
}

static void selectTarget(const String& args) {
  int at = findKeyword(args,"GOSUB");
  const bool call = at >= 0;
  if (!call) at = findKeyword(args,"GOTO");
  if (at <= 0) return runtimeError("Expected ON expression and target list");
  double index = evalExprFast(args.substring(0,at),isRadiansMode);
  if (runtimeFailed) return;
  if (!std::isfinite(index) || std::trunc(index) != index)
    return runtimeError("Expected integer selector");
  int start = at + (call ? 5 : 4), selected = 0;
  for (int i = 1; ; ++i) {
    int end = args.indexOf(',',start);
    String field = args.substring(start,end < 0 ? args.length() : end);
    field.trim();
    int number = parseLineNumber(field);
    if (!number) return;
    if (index == i) selected = number;
    if (end < 0) break;
    start = end + 1;
  }
  if (!selected) return;
  int destination = findLineIndex(selected);
  if (destination < 0) return runtimeError("Undefined line");
  if (call) callSubroutine(destination);
  else { pc = destination; jumped = true; }
}

static void closeLoop(uint8_t op, const String& args) {
  if (doTop < 0 || (gosubStackPtr >= 0 && doTop <= gosubStack[gosubStackPtr].doTop))
    return runtimeError("LOOP without DO");
  bool repeat = true;
  if (op == CMD_UNTIL || args.length()) {
    bool until = op == CMD_UNTIL || findKeyword(args,"UNTIL") == 0;
    if (!until && findKeyword(args,"WHILE") != 0)
      return runtimeError("Expected UNTIL or WHILE");
    String condition = args.substring(op == CMD_UNTIL ? 0 : 5);
    condition.trim();
    if (!condition.length()) return runtimeError("Missing loop condition");
    repeat = (evalExprFast(condition,isRadiansMode) != 0) != until;
    if (runtimeFailed) return;
  }
  Continuation opener = doStack[doTop--];
  if (repeat) resumeAt(opener);
}

void extendedStatement(const Instruction& ins, const String& args) {
  switch (ins.op) {
    case CMD_STOP:
      if (args.length()) return runtimeError("Unexpected command argument");
      stopped = afterStatement;
      paused = true;
      programState = IDLE;
      Serial.println("Stopped");
      return;
    case CMD_ON: return selectTarget(args);
    case CMD_DO:
      if (args.length()) {
        bool until = findKeyword(args,"UNTIL") == 0;
        if (!until && findKeyword(args,"WHILE") != 0) return runtimeError("Expected UNTIL or WHILE");
        String condition = args.substring(5);
        condition.trim();
        if (!condition.length()) return runtimeError("Missing loop condition");
        bool value = evalExprFast(condition,isRadiansMode) != 0;
        if (runtimeFailed) return;
        if (value == until) return skipLoop(nullptr,true);
      }
      if (checkStackSpace(doTop,MAX_LOOP_DEPTH,"DO"))
        doStack[++doTop] = {pc,int(ins.start),int(ins.limit),ins.branch};
      return;
    case CMD_LOOP: case CMD_UNTIL: return closeLoop(ins.op,args);
    case CMD_DATA: return;
    case CMD_READ: return readData(args);
    case CMD_RESTORE: {
      int row = args.length() ? findLineIndex(parseLineNumber(args)) : 0;
      if (row < 0) return runtimeError("Undefined line");
      resetData(row);
      return;
    }
    case CMD_DEF: return defineFunction(args);
  }
}
