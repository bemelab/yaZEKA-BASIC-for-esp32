#include "Language.h"
#include "Execution.h"
#include "Program.h"
#include "Commands.h"
#include "Expressions.h"
#include "Variables.h"
#include "Arrays.h"
#include "StringFunctions.h"

void stripComments(String& line) {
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

int statementEnd(const String& text, int start, int limit) {
  bool quoted = false;
  for (int i = start; i < limit; ++i) {
    char c = text.charAt(i);
    if (c == '"') quoted = !quoted;
    if (!quoted && c == ':') return i;
  }
  return limit;
}

// Walk instructions without executing either arm of a skipped conditional.
static bool closes(uint8_t op, uint8_t opener) {
  if (opener == CMD_DO) return op == CMD_LOOP || op == CMD_UNTIL;
  return op == (opener == CMD_FOR ? CMD_NEXT : CMD_WEND);
}

static bool balancedBranch(const SourceLine& line, int start, int limit, uint8_t opener) {
  int depth = 0;
  for (int i = 0; i < line.count; ++i) {
    const auto& cmd = line.code[i];
    if (cmd.start < start || cmd.start >= limit) continue;
    if (cmd.op == opener) ++depth;
    if (closes(cmd.op,opener) && --depth < 0) return false;
  }
  return depth == 0;
}

void skipLoop(const String* counter, bool doLoop) {
  const uint8_t opener = counter ? CMD_FOR : (doLoop ? CMD_DO : CMD_WHILE);
  String names[MAX_LOOP_DEPTH];
  const Continuation body = afterStatement;
  int depth = 0;
  for (int row = body.line; row < programSize; ++row) {
    const bool sameLine = row == body.line;
    if (sameLine && body.offset < 0) continue;
    const auto& line = listing[row];
    const int limit = sameLine ? body.end : line.length;
    for (int i = 0; i < line.count; ++i) {
      const auto& cmd = line.code[i];
      if (sameLine && cmd.start < body.offset) continue;
      if (cmd.start >= limit) break;
      const int start = cmd.end+1;
      if (cmd.op == CMD_IF) {
        if (!cmd.thenAt ||
            !balancedBranch(line,cmd.thenAt+4,cmd.elseAt ? cmd.elseAt : limit,opener) ||
            (cmd.elseAt && !balancedBranch(line,cmd.elseAt+4,limit,opener))) {
          runtimeError("Ambiguous loop in skipped IF");
          return;
        }
        break;
      }
      if (cmd.op == opener) {
        if (counter) {
          if (depth >= MAX_LOOP_DEPTH - 1) {
            runtimeError("FOR nesting limit exceeded");
            return;
          }
          int eq = line.text.indexOf('=',cmd.argument);
          if (eq < cmd.argument || eq >= cmd.end) {
            runtimeError("Incomplete FOR statement");
            return;
          }
          names[depth] = line.text.substring(cmd.argument,eq);
          names[depth].trim();
          if (!isValidVarName(names[depth]) || names[depth].endsWith("$")) {
            runtimeError("Invalid FOR variable");
            return;
          }
        }
        ++depth;
        continue;
      }
      if (!closes(cmd.op,opener)) continue;
      String name = line.text.substring(cmd.argument,cmd.end);
      name.trim();
      if (!counter && !doLoop && name.length()) {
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
  runtimeError(doLoop ? "DO without LOOP" : counter ? "FOR without NEXT" : "WHILE without WEND");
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
    } else if (doTop >= 0) {
      pc = doStack[doTop].line;
      runtimeError("DO without LOOP");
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

  executeBytecode(resume.offset, resume.end ? resume.end : listing[pc].length, resume.branch);
  if (programState == RUNNING && !jumped) ++pc;
}
