#include "Execution.h"
#include "Expressions.h"
#include "Program.h"
#include "Variables.h"

// Only cache complete numbered statements. IF branches, comments, LET,
// immediate commands and resumed statements keep the normal parser.
namespace {
constexpr int capacity = 16;
enum class Op : uint8_t { Empty, Assign, Next };
struct Entry {
  String operand;
  int line;
  int target;
  Op op;
};
Entry entries[capacity];

void remember(const String& line, Op op, const String& operand, int target) {
  if (programState != RUNNING || pc < 0 || pc >= programSize ||
      line != programLines[pc]) return;
  Entry& entry = entries[pc % capacity];
  entry.op = Op::Empty;
  entry.operand = operand;
  if (entry.operand != operand) return;
  entry.line = pc;
  entry.target = target;
  entry.op = op;
}
}

void clearPreparedLines() {
  for (auto& entry : entries) {
    entry.op = Op::Empty;
    releaseText(entry.operand);
  }
}

void rememberAssignment(const String& line, const String& name, const String& rhs) {
  const int target = findVariable(name);
  if (target >= 0) remember(line, Op::Assign, rhs, target);
}

void rememberNext(const String& line, const String& name) {
  remember(line, Op::Next, name, -1);
}

bool executePreparedLine() {
  const Entry& entry = entries[pc % capacity];
  if (entry.op == Op::Empty || entry.line != pc) return false;
  afterStatement = {pc, -1, static_cast<int>(programLines[pc].length()), false};
  if (entry.op == Op::Next) {
    executeNextCounter(entry.operand);
  } else {
    if (!validVariableIndex(entry.target)) return false;
    const double value = evalExprFast(entry.operand, isRadiansMode);
    if (!runtimeFailed) variables[entry.target].value = value;
  }
  return true;
}
