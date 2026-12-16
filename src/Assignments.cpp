#include "Console.h"
#include "Execution.h"
#include "Arrays.h"
#include "Expressions.h"
#include "Program.h"
#include "StringFunctions.h"
#include "Variables.h"

// Immediate, numbered, compound and conditional assignments share one parser.
void executeAssignment(const String& line, bool echo) {
  const int eq = expressionSeparator(line, 0, '=', false);
  if (runtimeFailed) return;
  if (eq <= 0 || eq == (int)line.length()) {
    runtimeError("Expected assignment");
    return;
  }
  String lhs = line.substring(0, eq);
  lhs.trim();
  String rhs = line.substring(eq + 1);
  rhs.trim();
  const int lp = lhs.indexOf('(');
  String name = lp < 0 ? lhs : lhs.substring(0, lp);
  name.trim();
  name.toUpperCase();
  if (!checkWritableName(name)) return;
  if (!isValidVarName(name) || (lp >= 0 && name.endsWith("$"))) {
    runtimeError("Invalid variable name");
    return;
  }
  if (name.endsWith("$")) {
    String text = evalStringExpr(rhs);
    setStringValue(name, text);
    if (echo && !runtimeFailed) Serial.println(text);
    return;
  }

  int coords[MAX_DIMENSIONS] = {};
  int rank = 0;
  if (lp >= 0) {
    if (!lhs.endsWith(")")) {
      runtimeError("Invalid array assignment");
      return;
    }
    int start = lp + 1;
    while (true) {
      int end = expressionSeparator(lhs, start, ',', true);
      if (runtimeFailed) return;
      if (rank == MAX_DIMENSIONS || end == start) {
        runtimeError("Invalid array index or rank");
        return;
      }
      coords[rank++] = arrayIndex(evalExprFast(lhs.substring(start, end), isRadiansMode));
      if (runtimeFailed) return;
      if (lhs.charAt(end) == ')') {
        if (end != (int)lhs.length() - 1) {
          runtimeError("Invalid array assignment");
          return;
        }
        break;
      }
      start = end + 1;
    }
  }
  const double value = evalExprFast(rhs, isRadiansMode);
  if (runtimeFailed) return;
  switch (rank) {
    case 0: setVariableValue(name, value); break;
    case 1: setArrayValue(name, coords[0], value); break;
    case 2: setArrayValue2D(name, coords[0], coords[1], value); break;
    case 3: setArrayValue3D(name, coords[0], coords[1], coords[2], value); break;
  }
  if (!echo && !runtimeFailed && programState == RUNNING) {
    if (!rank) rememberAssignment(line, name, rhs);
    if (rank == 1 && programLines[pc] == line) {
      const String subscript = lhs.substring(lp + 1, lhs.length() - 1);
      if (subscript.length() == lhs.length() - lp - 2)
        rememberAssignment(line, name, rhs, &subscript);
    }
  }
  if (!echo || runtimeFailed) return;
  Serial.print(name);
  for (int i = 0; i < rank; ++i) {
    Serial.print(i == 0 ? "(" : ",");
    Serial.print(coords[i]);
  }
  if (rank) Serial.print(")");
  Serial.print(" = ");
  printNumber(value);
  Serial.println();
}
