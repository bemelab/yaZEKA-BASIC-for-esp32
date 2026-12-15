#include <float.h>
#include <math.h>
#include <cmath>
#include <stdint.h>
#include "Execution.h"
#include "Program.h"
#include "Commands.h"
#include "Expressions.h"
#include "Variables.h"
#include "Arrays.h"
#include "StringFunctions.h"

// Validate the complete target before modifying either stack or PC.
static void jumpToLine(const String& target, const String* call = nullptr) {
  const int number = parseLineNumber(target);
  if (!number) return;
  int destination = findLineIndex(number);
  if (destination < 0) {
    runtimeError("Undefined line");
    return;
  }
  if (call) {
    rememberCall(*call, destination);
    callSubroutine(destination);
  } else {
    pc = destination;
    jumped = true;
  }
}

void callSubroutine(int destination) {
  if (!checkStackSpace(gosubStackPtr, MAX_GOSUB_DEPTH, "GOSUB")) return;
  gosubStack[++gosubStackPtr] = {afterStatement, static_cast<int8_t>(forLoopStackPtr),
                                 static_cast<int8_t>(whileLoopStackPtr)};
  pc = destination;
  jumped = true;
}

void returnFromSubroutine() {
  if (gosubStackPtr < 0) {
    runtimeError("RETURN without GOSUB");
    return;
  }
  const CallFrame& call = gosubStack[gosubStackPtr--];
  forLoopStackPtr = call.forTop;
  whileLoopStackPtr = call.whileTop;
  resumeAt(call.resume);
}

void executeRandomize(const String& args) {
  if (!args.length()) {
    randomSeed(esp_random());
    return;
  }
  double seed = evalExprFast(args, isRadiansMode);
  if (runtimeFailed) return;
  if (!std::isfinite(seed) || seed < 0 || seed > UINT32_MAX || trunc(seed) != seed) {
    runtimeError("Invalid random seed");
    return;
  }
  randomSeed(static_cast<uint32_t>(seed));
}

void executeSingleStatement(String line, int offset) {
  line.trim();
  if (line.length() == 0) return;

  String command, args;
  int firstSpace = line.indexOf(' ');

  if (firstSpace != -1) {
    command = line.substring(0, firstSpace);
    args = line.substring(firstSpace + 1);
  } else {
    command = line;
    args = "";
  }

  command.toUpperCase();
  args.trim();

  // Use fast token lookup instead of string comparisons
  uint8_t cmd = lookupCommand(command);

  if (args.length() && (cmd == CMD_RETURN || cmd == CMD_WEND || cmd == CMD_END ||
                        cmd == CMD_RAD || cmd == CMD_DEG)) {
    runtimeError("Unexpected command argument");
    return;
  }

  switch (cmd) {
    case CMD_REM:
      // Comment - do nothing
      break;

    case CMD_RAD:
      isRadiansMode = true;
      break;

    case CMD_DEG:
      isRadiansMode = false;
      break;

    case CMD_RANDOMIZE:
      executeRandomize(args);
      break;

    case CMD_END:
      programState = IDLE;
      break;

    case CMD_PRINT:
      printExpressions(args);
      break;

    case CMD_INPUT: {
      String prompt = "? ";
      String varPart = args;

      if (args.startsWith("\"")) {
        int endQuote = args.indexOf("\"", 1);
        if (endQuote != -1) {
          prompt = args.substring(1, endQuote);
          int sepPos = endQuote + 1;
          while (sepPos < (int)args.length() && (args.charAt(sepPos) == ' ' || args.charAt(sepPos) == ';' || args.charAt(sepPos) == ',')) {
            sepPos++;
          }
          varPart = args.substring(sepPos);
          varPart.trim();
        }
      }

      if (!checkWritableName(varPart)) return;
      if (!isValidVarName(varPart)) {
        runtimeError("Invalid INPUT variable");
        return;
      }
      varPart.toUpperCase();
      awaitingInputVarName = varPart;
      pendingInput = afterStatement;
      programState = AWAIT_INPUT;
      Serial.print(prompt);
      break;
    }

    case CMD_GOTO:
      jumpToLine(args);
      break;

    case CMD_PREC: {
      setPrecision(args);
      break;
    }

    case CMD_DIM:
      executeDim(args);
      break;

    case CMD_IF: {
      const int thenPos = findKeyword(line, "THEN", firstSpace + 1);
      if (thenPos < 0) {
        runtimeError("IF without THEN");
        return;
      }
      const int thenStart = thenPos + 4;
      const int elsePos = findKeyword(line, "ELSE", thenStart);
      String condition = line.substring(firstSpace + 1, thenPos);
      String yes = elsePos < 0 ? line.substring(thenStart) : line.substring(thenStart, elsePos);
      String no = elsePos < 0 ? String() : line.substring(elsePos + 4);
      condition.trim();
      int firstYes = 0;
      while (firstYes < (int)yes.length() && isspace(yes.charAt(firstYes))) ++firstYes;
      if (!condition.length() || firstYes == (int)yes.length() || (elsePos >= 0 && !no.length())) {
        runtimeError("Incomplete IF statement");
        return;
      }
      const bool takeThen = evalExprFast(condition, isRadiansMode) != 0;
      if (runtimeFailed || (!takeThen && elsePos < 0)) return;
      String& selected = takeThen ? yes : no;
      int start = 0;
      while (start < (int)selected.length() && isspace(selected.charAt(start))) ++start;
      if (isDigit(selected.charAt(start))) {
        int colon = selected.indexOf(':');
        String target = colon < 0 ? selected : selected.substring(0, colon);
        target.trim();
        jumpToLine(target);
      } else {
        executeStatements(selected, offset + (takeThen ? thenStart : elsePos + 4), true);
      }
      break;
    }

  case CMD_FOR: {
    int eqPos = args.indexOf('=');
    int toPos = eqPos < 0 ? -1 : findKeyword(args, "TO", eqPos + 1);
    int stepPos = toPos < 0 ? -1 : findKeyword(args, "STEP", toPos + 2);

    if (eqPos < 0 || toPos < 0) {
      runtimeError("Incomplete FOR statement");
      return;
    }
    {
      String varName = args.substring(0, eqPos);
      varName.trim();
      varName.toUpperCase();
      if (!checkWritableName(varName)) return;
      if (!isValidVarName(varName) || varName.endsWith("$")) {
        runtimeError("Invalid FOR variable");
        return;
      }
      for (int i = 0; i <= forLoopStackPtr; ++i) {
        if (forLoopStack[i].varName == varName) {
          runtimeError("FOR counter already active");
          return;
        }
      }
      String startExpr = args.substring(eqPos + 1, toPos);
      String endExpr, stepExpr;

      if (stepPos != -1) {
        endExpr = args.substring(toPos + 2, stepPos);
        stepExpr = args.substring(stepPos + 4);
      } else {
        endExpr = args.substring(toPos + 2);
        stepExpr = "1";
      }

      const double limit = evalExprFast(endExpr, isRadiansMode);
      if (runtimeFailed) return;
      const double step = evalExprFast(stepExpr, isRadiansMode);
      if (runtimeFailed) return;
      if (step == 0) {
        runtimeError("FOR STEP cannot be zero");
        return;
      }
      const double start = evalExprFast(startExpr, isRadiansMode);
      if (runtimeFailed) return;
      const bool empty = step > 0 ? start > limit : start < limit;
      if (!empty && !checkStackSpace(forLoopStackPtr, MAX_LOOP_DEPTH, "FOR")) return;
      const int counter = getOrCreateVariable(varName);
      if (counter < 0) return;
      variables[counter].value = start;

      if (empty) {
        skipLoop(&varName);
        return;
      }

      // Commit only after all expressions and the counter assignment succeeded.
      auto& frame = forLoopStack[++forLoopStackPtr];
      frame.varName = varName;
      frame.counterIndex = counter;
      // Even the final step past the limit is exact for these integer ranges.
      auto smallInteger = [](double x) { return fabs(x) <= 2147483648.0 && trunc(x) == x; };
      frame.integral = smallInteger(start) && smallInteger(limit) && smallInteger(step);
      frame.endValue = limit;
      frame.stepValue = step;
      frame.origin = start;
      frame.steps = 0;
      frame.body = afterStatement;
    }
    break;
  }

  case CMD_NEXT: {
    String varName = args;
    varName.trim();
    varName.toUpperCase();
    rememberNext(line, varName);
    executeNextCounter(varName);
    break;
  }

  case CMD_WHILE: {
    double condResult = evalExprFast(args, isRadiansMode);
    if (runtimeFailed) return;

    if (condResult != 0) {
      if (checkStackSpace(whileLoopStackPtr, MAX_LOOP_DEPTH, "WHILE")) {
        Continuation condition = afterStatement;
        condition.offset = offset;
        whileLoopStack[++whileLoopStackPtr].condition = condition;
      }
    } else {
      skipLoop(nullptr);
    }
    break;
  }

  case CMD_WEND: {
    if (whileLoopStackPtr < 0 ||
        (gosubStackPtr >= 0 && whileLoopStackPtr <= gosubStack[gosubStackPtr].whileTop)) {
      runtimeError("WEND without WHILE");
    } else {
      resumeAt(whileLoopStack[whileLoopStackPtr--].condition);
    }
    break;
  }

  case CMD_GOSUB:
    jumpToLine(args, &line);
    break;

  case CMD_RETURN:
    rememberCall(line, -1);
    returnFromSubroutine();
    break;

  case CMD_LET:
    executeAssignment(args, false);
    break;
  default:
    executeAssignment(line, false);
    break;
  }
}

// A bare NEXT resolves the active counter each time the line is reached.
void executeNextCounter(const String& name) {
  const String& varName = !name.length() && forLoopStackPtr >= 0
      ? forLoopStack[forLoopStackPtr].varName : name;
  if (gosubStackPtr >= 0 && forLoopStackPtr <= gosubStack[gosubStackPtr].forTop) {
    runtimeError("NEXT without matching FOR");
    return;
  }
  if (forLoopStackPtr < 0 || forLoopStack[forLoopStackPtr].varName != varName) {
    runtimeError("NEXT without matching FOR");
  } else {
    auto& frame = forLoopStack[forLoopStackPtr];
    double& counter = variables[frame.counterIndex].value;
    const double current = counter;
    const double step = frame.stepValue;
    double val;
    if (frame.integral && current == frame.origin) {
      val = current + step;
      frame.origin = val;
    } else {
      frame.integral = false;
      // Compute from the origin to avoid accumulating rounding errors.
      // A BASIC assignment to the counter starts a new sequence.
      if (current != fma(frame.steps, step, frame.origin)) {
        frame.origin = current;
        frame.steps = 0;
      }
      // The product alone may overflow even when the sum is representable.
      val = fma(++frame.steps, step, frame.origin);
      if (!std::isfinite(val)) {
        runtimeError("FOR counter overflow");
        return;
      }
      if (current != frame.endValue && val == current) {
        runtimeError("FOR STEP too small to advance counter");
        return;
      }
      // Allow rounding at the endpoint, never a substantial part of a step.
      const double scale = fmax(fabs(frame.origin), fmax(fabs(val), fabs(step)));
      const double tolerance = fmin(4 * DBL_EPSILON * scale, fabs(step) / 8);
      if (current != frame.endValue && fabs(val - frame.endValue) <= tolerance)
        val = frame.endValue;
    }
    counter = val;
    const bool loopContinues = step > 0 ? val <= frame.endValue : val >= frame.endValue;

    if (current != frame.endValue && loopContinues) {
      resumeAt(frame.body);
    } else {
      forLoopStackPtr--;
    }
  }
}
