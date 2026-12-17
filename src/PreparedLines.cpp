#include "Execution.h"
#include "Arrays.h"
#include "Commands.h"
#include "Expressions.h"
#include "Program.h"
#include "Variables.h"

// Prepare only complete numbered statements after successful execution.
// Compound statements, ELSE and resumed branches keep the normal parser.
namespace {
constexpr int capacity = 16;
enum class Op : uint8_t { Empty, Assign, Next, StoreArray, GuardedAssign, Return };
struct Entry {
  String operand;
  String argument;  // Guard or subscript, evaluated again on every visit.
  int line;
  int target;
  Op op;
  int8_t operandHint;
  int8_t argumentHint;
  int8_t indexVariable;
};
Entry entries[capacity];

void remember(Op op, const String& operand, int target,
              const String* argument = nullptr) {
  if (programState != RUNNING || pc < 0 || pc >= programSize) return;
  Entry& entry = entries[pc % capacity];
  entry.op = Op::Empty;
  entry.operand = operand;
  if (entry.operand != operand) return;
  if (argument) {
    entry.argument = *argument;
    if (entry.argument != *argument) return;
  }
  entry.operandHint = entry.argumentHint = -1;
  // Bind the slot only. The current value and bounds can change every iteration.
  entry.indexVariable = op == Op::StoreArray && isValidVarName(entry.argument)
                          ? findVariable(entry.argument) : -1;
  entry.line = pc;
  entry.target = target;
  entry.op = op;
}
}

void invalidatePreparedHints(int index) {
  for (auto& entry : entries) {
    if (index < 0 || entry.operandHint == index) entry.operandHint = -1;
    if (index < 0 || entry.argumentHint == index) entry.argumentHint = -1;
  }
}

void clearPreparedLines() {
  for (auto& entry : entries) {
    entry.op = Op::Empty;
    releaseText(entry.operand);
    releaseText(entry.argument);
  }
}

void rememberAssignment(const String& name, const String& rhs, const String* subscript) {
  const auto& row = listing[pc];
  const int target = findVariable(name);
  if (target < 0) return;
  if (row.count == 1) {
    remember(subscript ? Op::StoreArray : Op::Assign, rhs, target, subscript);
  } else if (!subscript && afterStatement.branch && row.count == 2 &&
             row.code[0].op == CMD_IF && !row.code[0].elseAt) {
    remember(Op::GuardedAssign, rhs, target, &row.code[0].operand);
  }
}

void rememberNext(const String& name) {
  if (listing[pc].count != 1) return;
  const int index = name.length() && forLoopStackPtr >= 0
      ? forLoopStack[forLoopStackPtr].counterIndex : -1;
  remember(Op::Next, name, index);
}

void rememberReturn() {
  if (listing[pc].count == 1) remember(Op::Return, "", -1);
}

bool BASIC_HOT executePreparedLine() {
  Entry& entry = entries[pc % capacity];
  if (entry.op == Op::Empty || entry.line != pc) return false;
  afterStatement = {pc, -1, listing[pc].length, false};
  if (entry.op == Op::Next) {
    executeNextCounter(entry.operand,entry.target);
  } else if (entry.op == Op::Return) {
    returnFromSubroutine();
  } else {
    if (!validVariableIndex(entry.target)) return false;
    int subscript = 0;
    if (entry.op == Op::GuardedAssign) {
      if (evalPrepared(entry.argument, entry.argumentHint) == 0 || runtimeFailed) return true;
    } else if (entry.op == Op::StoreArray) {
      const int index = entry.indexVariable;
      if (index >= 0 && !validVariableIndex(index)) return false;
      subscript = arrayIndex(index >= 0 ? variables[index].value
                                       : evalPrepared(entry.argument, entry.argumentHint));
      if (runtimeFailed) return true;
    }
    const double value = evalPrepared(entry.operand, entry.operandHint);
    if (runtimeFailed) return true;
    Variable& target = variables[entry.target];
    if (entry.op != Op::StoreArray) {
      target.value = value;
    } else if (target.numDims == 1 && target.arrayData &&
               subscript >= 0 && subscript < target.totalSize) {
      target.arrayData[subscript] = value;
    } else {
      // Preserve automatic growth and the original rank and bounds errors.
      setArrayValue(target.name, subscript, value);
    }
  }
  return true;
}
