#include "Execution.h"
#include "Program.h"
#include "Commands.h"
#include "Expressions.h"
#include "Variables.h"
#include "Arrays.h"
#include "StringFunctions.h"

static void stripComments(String& line) {
  // Remove comments before splitting statements or choosing an IF branch.
  bool inQuote = false;
  bool statementStart = true;
  for (int i = 0; i < (int)line.length(); ++i) {
    char c = line.charAt(i);
    if (c == '"') {
      inQuote = !inQuote;
      statementStart = false;
      continue;
    }
    if (inQuote || isspace(c)) continue;
    if (c == '\'') {
      line.remove(i);
      break;
    }
    if (c == ':') {
      statementStart = true;
      continue;
    }
    if (isAlpha(c)) {
      int start = i;
      while (i + 1 < (int)line.length() &&
             (isalnum(line.charAt(i + 1)) || line.charAt(i + 1) == '$')) ++i;
      char next = line.charAt(i + 1);
      if (statementStart && i - start == 2 &&
          (!next || isspace(next) || next == ':') &&
          line.substring(start, i + 1).equalsIgnoreCase("REM")) {
        // Keep REM itself as a no-op, including after THEN or ELSE.
        line.remove(i + 1);
        break;
      }
      if (i - start == 3) {
        String word = line.substring(start, i + 1);
        statementStart = word.equalsIgnoreCase("THEN") || word.equalsIgnoreCase("ELSE");
        continue;
      }
    }
    statementStart = false;
  }
  line.trim();
}

static int statementEnd(const String& text, int start, int limit) {
  bool quoted = false;
  for (int i = start; i < limit; ++i) {
    char c = text.charAt(i);
    if (c == '"') quoted = !quoted;
    if (!quoted && c == ':') return i;
  }
  return limit;
}

// Scan without executing the skipped body or pushing a loop frame. Keep pc
// on the opener until a valid matching NEXT has been found.
static bool balancedBranch(const String& line, int start, int limit, bool counted) {
  int depth = 0;
  while (start < limit) {
    const int end = statementEnd(line, start, limit);
    String statement = line.substring(start, end);
    statement.trim();
    int space = statement.indexOf(' ');
    String cmd = space < 0 ? statement : statement.substring(0, space);
    cmd.toUpperCase();
    if (cmd == (counted ? "FOR" : "WHILE")) ++depth;
    if (cmd == (counted ? "NEXT" : "WEND") && --depth < 0) return false;
    start = end + 1;
  }
  return depth == 0;
}

void skipLoop(const String* counter) {
  // A null counter selects WHILE. Only FOR needs nested counter names.
  String names[MAX_LOOP_DEPTH];
  const Continuation body = afterStatement;
  int depth = 0;
  for (int row = body.line; row < programSize; ++row) {
    const bool sameLine = row == body.line;
    if (sameLine && body.offset < 0) continue;
    String line = programLines[row];
    stripComments(line);
    int start = sameLine ? body.offset : 0;
    const int limit = sameLine ? body.end : (int)line.length();
    while (start < limit) {
      const int statementStart = start;
      const int end = statementEnd(line, start, limit);
      String stmt = line.substring(start, end);
      stmt.trim();
      start = end + 1;
      if (!stmt.length()) continue;
      int space = stmt.indexOf(' ');
      String command = space < 0 ? stmt : stmt.substring(0, space);
      command.toUpperCase();
      // An unselected IF owns the remainder of its line.
      if (command == "IF") {
        // Never evaluate a condition while skipping. Both alternatives must
        // leave the enclosing loop depth unchanged.
        const String tail = line.substring(0, limit);
        const int thenPos = findKeyword(tail, "THEN", statementStart);
        const int alt = thenPos < 0 ? -1 : findKeyword(tail, "ELSE", thenPos + 4);
        if (thenPos < 0 ||
            !balancedBranch(tail, thenPos + 4, alt < 0 ? limit : alt, counter != nullptr) ||
            (alt >= 0 && !balancedBranch(tail, alt + 4, limit, counter != nullptr))) {
          runtimeError("Ambiguous loop in skipped IF");
          return;
        }
        break;
      }
      if (command == (counter ? "FOR" : "WHILE")) {
        if (counter) {
          if (depth >= MAX_LOOP_DEPTH - 1) {
            runtimeError("FOR nesting limit exceeded");
            return;
          }
          int eq = stmt.indexOf('=');
          if (space < 0 || eq <= space) {
            runtimeError("Incomplete FOR statement");
            return;
          }
          names[depth] = stmt.substring(space + 1, eq);
          names[depth].trim();
          if (!isValidVarName(names[depth]) || names[depth].endsWith("$")) {
            runtimeError("Invalid FOR variable");
            return;
          }
        }
        ++depth;
        continue;
      }
      if (command != (counter ? "NEXT" : "WEND")) continue;
      String name = space < 0 ? String() : stmt.substring(space + 1);
      name.trim();
      if (!counter && name.length()) {
        runtimeError("Unexpected command argument");
        return;
      }
      if (counter && name.length() && !name.equalsIgnoreCase(depth ? names[depth - 1] : *counter)) {
        runtimeError("NEXT without matching FOR");
        return;
      }
      if (depth > 0) {
        --depth;
        continue;
      }
      resumeAt({row, start < limit ? start : -1, limit, sameLine && body.branch});
      return;
    }
  }
  runtimeError(counter ? "FOR without NEXT" : "WHILE without WEND");
}

void executeNextBasicLine() {
  if (pc >= programSize) {
    // A natural fall-through with an active loop points back to its opener.
    if (gosubStackPtr >= 0) {
      pc = gosubStack[gosubStackPtr].resume.line;
      runtimeError("GOSUB without RETURN");
      gosubStackPtr = -1;
    } else if (forLoopStackPtr >= 0) {
      pc = forLoopStack[forLoopStackPtr].body.line;
      runtimeError("FOR without NEXT");
      forLoopStackPtr = -1;
    } else if (whileLoopStackPtr >= 0) {
      pc = whileLoopStack[whileLoopStackPtr].condition.line;
      runtimeError("WHILE without WEND");
      whileLoopStackPtr = -1;
    } else {
      programState = IDLE;
    }
    return;
  }

  jumped = false;
  const Continuation resume = resumePosition;
  resumePosition = {};

  if (!resume.end && executePreparedLine()) {
    if (programState == RUNNING && !jumped) ++pc;
    return;
  }

  String line = programLines[pc];

  if (line.startsWith("'")) {
    pc++;
    return;
  }

  stripComments(line);

  if (line.length() == 0) {
    pc++;
    return;
  }

  if (resume.end > 0) {
    executeStatements(line.substring(resume.offset, resume.end), resume.offset, resume.branch);
  } else {
    executeStatements(line, 0, false);
  }
  if (programState == RUNNING && !jumped) ++pc;
}

// Keep offsets relative to the original stored line, including leading spaces.
void executeStatements(const String& text, int base, bool branch) {
  const int length = text.length();
  int start = 0;
  while (start < length && programState == RUNNING && !jumped) {
    while (start < length && isspace(text.charAt(start))) ++start;
    if (start == length) break;
    const bool conditional = text.substring(start, start + 3).equalsIgnoreCase("IF ");
    if (conditional && branch) {
      runtimeError("Nested IF requires a separate line");
      return;
    }

    // IF selects a branch from the entire remaining line, including colons.
    const int end = conditional ? length : statementEnd(text, start, length);
    int next = end + 1;
    afterStatement = {pc, next < length ? base + next : -1, base + length, branch};
    if (end > start) executeSingleStatement(text.substring(start, end), base + start);
    start = next;
  }
}
