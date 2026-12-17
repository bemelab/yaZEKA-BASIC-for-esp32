#include "StringFunctions.h"
#include <cstdio>
#include "Language.h"
#include "Calculator.h"
#include "BasicConfig.h"
#include "Program.h"
#include "Variables.h"
#include "Expressions.h"
#include <cmath>
#include <limits.h>
#include <memory>
#include <new>

ExprCache exprCache[MAX_EXPR_CACHE];
int exprCacheCount = 0;
Calculator calculator;

int roundToInt(double v) {
  if (!std::isfinite(v) || v > INT_MAX || v < INT_MIN) {
    runtimeError("Number outside integer range");
    return 0;
  }
  return (int)(v + (v >= 0 ? 0.5 : -0.5));
}

double evalUncached(const String& expr, bool isRad) {
  return calculator.evaluatePostfix(calculator.toPostfix(expr), isRad);
}

static int arity(const String& name) {
  if (name == "MIN" || name == "MAX" || name == "HYPOT" ||
      name == "ATAN2" || name == "ATAN2D" || name == "POW") return 2;
  return 1;
}

String Calculator::toPostfix(String input, bool* dynamic, bool speculative) {
  bool failed = false;
  auto invalid = [&](const char* message = "Invalid expression") -> String {
    failed = true;
    if (!speculative) runtimeError(message);
    return "";
  };
  input.replace("\xCF\x80", "pi");
  input.trim();
  std::unique_ptr<String[]> ops(new (std::nothrow) String[STACK_SIZE]);
  if (!ops) return invalid("Out of memory");
  int top = 0;
  auto push = [&](const String& op) {
    if (top == STACK_SIZE) invalid("Operator stack overflow");
    else if (!op.length() || !ops[top].reserve(op.length())) invalid("Out of memory");
    else {
      ops[top] = op;
      if (ops[top] != op) invalid("Out of memory");
      else ++top;
    }
  };
  // Each pair of parentheses owns its own argument count.
  uint8_t args[STACK_SIZE] = {};
  int depth = 0;
  String out;
  auto emit = [&](const String& token, size_t length) {
    if (failed || runtimeFailed) return;
    const size_t end = out.length() + length + 1;
    if (!length || token.length() != length || !out.reserve(end)) {
      invalid("Out of memory");
      return;
    }
    out += token;
    out += " ";
    if (out.length() != end) invalid("Out of memory");
  };
  auto pop = [&]() {
    --top;
    emit(ops[top], ops[top].length());
  };
  bool needValue = true;
  int i = 0;
  const int length = input.length();
  while (i < length && !failed && !runtimeFailed) {
    char c = input.charAt(i);
    if (isspace(c)) { ++i; continue; }
    if (isDigit(c) || c == '.') {
      if (!needValue) return invalid();
      int start = i, dots = 0, digits = 0;
      while (i < length) {
        char n = input.charAt(i);
        if (isDigit(n)) ++digits;
        else if (n == '.') ++dots;
        else break;
        ++i;
      }
      if (dots > 1 || digits == 0) return invalid();
      emit(input.substring(start, i), i-start);
      needValue = false;
      continue;
    }

    String op;
    if (isAlpha(c)) {
      int start = i++;
      while (i < length && isalnum(input.charAt(i))) ++i;
      String name = input.substring(start, i);
      if (name.length() != size_t(i-start)) return invalid("Out of memory");
      name.toUpperCase();
      while (i < length && isspace(input.charAt(i))) ++i;
      if (name == "AND" || name == "OR" || name == "XOR") {
        op = name;
      } else {
        if (!needValue) return invalid();
        bool call = input.charAt(i) == '(';
        if (name == "PI" || name == "E") emit(name, name.length());
        else if (name == "FRE" && !call) emit("0 FRE", 5);
        else if (name == "MILLIS" && !call) emit("0 MILLIS", 8);
        else if (call && (definedFunction(name) || name == "LEN" || name == "ASC" || name == "VAL" || name == "INSTR")) {
          if (speculative) return "";
          // Stream the whole call as one operand. Do not evaluate its arguments
          // until the VM reaches it, even when they contain nested calls.
          if (dynamic) *dynamic = true;
          const int end = expressionSeparator(input, i + 1, '\0', true);
          if (failed || runtimeFailed) return "";
          const size_t expected = out.length() + name.length() + end - i + 3;
          out += "@";
          out += name;
          out += input.substring(i, end + 1);
          out += " ";
          if (out.length() != expected) return invalid("Out of memory");
          i = end + 1;
        }
        else if (isFunc(name)) {
          if (!call && arity(name) != 1) return invalid();
          push(name);
          continue;
        } else if (!isValidVarName(name)) return invalid();
        else if (call) {
          push("ARRAY_" + name);
          continue;
        } else emit("VAR_" + name, name.length()+4);
        needValue = false;
        continue;
      }
    } else if (c == '(') {
      if (!needValue) return invalid();
      if (depth >= STACK_SIZE) return invalid("Operator stack overflow");
      args[depth++] = 1;
      push("(");
      ++i;
      continue;
    } else if (c == ')' || c == ',') {
      if (!depth) return invalid();
      while (top && ops[top-1] != "(") pop();
      if (!top) return invalid();
      if (c == ',') {
        if (needValue || args[depth-1] >= MAX_DIMENSIONS) return invalid();
        ++args[depth-1];
        needValue = true;
      } else {
        --top;
        int count = args[--depth];
        String fn = top ? ops[top-1] : String();
        if (!needValue && fn == "FRE") return invalid();
        if (needValue) {
          if ((fn != "MILLIS" && fn != "FRE") || count != 1) return invalid();
          emit("0", 1);
        }
        if (fn.startsWith("ARRAY_")) {
          --top;
          emit(String("GET") + String(count) + "_" + fn.substring(6), fn.length()-1);
        } else if (isFunc(fn)) {
          if (count != arity(fn)) return invalid();
          pop();
        } else if (count != 1) return invalid();
        needValue = false;
      }
      ++i;
      continue;
    } else {
      ++i;
      if (needValue && (c == '-' || c == '+')) {
        if (c == '-') push("~");
        continue;
      }
      if (String("+-*/%^<>=!").indexOf(c) < 0) return invalid();
      op = String(c);
      char next = input.charAt(i);
      if (((c == '<' || c == '>' || c == '!') && next == '=') ||
          (c == '<' && next == '>')) op += input.charAt(i++);
      if (op == "!") return invalid();
    }

    if (needValue) return invalid();
    int precedence = getPrecedence(op);
    while (top && ops[top-1] != "(") {
      int previous = getPrecedence(ops[top-1]);
      if (previous < precedence || (previous == precedence && op == "^")) break;
      pop();
    }
    push(op);
    needValue = true;
  }
  if (failed || runtimeFailed) return "";
  if (depth || needValue) return invalid();
  while (top) pop();
  if (failed || runtimeFailed) return "";
  out.trim();
  return out;
}

int Calculator::getPrecedence(String o) {
  if (isFunc(o)) return 6;
  if (o == "^" || o == "~") return 5;
  if (o == "*" || o == "/" || o == "%") return 4;
  if (o == "+" || o == "-") return 3;
  if (o == "<" || o == ">" || o == "<=" || o == ">=" || o == "=" || o == "<>" || o == "!=") return 2;
  if (o == "AND" || o == "OR" || o == "XOR") return 1;
  return 0;
}

bool Calculator::isFunc(const String& t) {
  static const char* const f[] = {"SIN", "COS", "TAN", "ASIN", "ACOS", "ATAN", "SIND", "COSD", "TAND",
                     "ASIND", "ACOSD", "ATAND",
                     "SEC", "CSC", "COT", "ASEC", "ACSC", "ACOT",
                     "SECD", "CSCD", "COTD", "ASECD", "ACSCD", "ACOTD",
                     "SINH", "COSH", "TANH", "ASINH", "ACOSH", "ATANH", "LN", "LOG", "EXP",
                     "SQRT", "SQR", "RAD", "DEG", "ABS", "FLOOR", "CEIL", "ROUND",
                     "RND", "INT", "SGN", "MIN", "MAX", "NOT", "ATN", "FIX", "FRAC",
                     "FACT", "HYPOT", "ATAN2", "ATAN2D", "LOG2", "POW", "MILLIS", "FRE",
                     "LEN", "ASC", "VAL", "INSTR"};
  for (const char* i : f) {
    if (t.equalsIgnoreCase(i)) return true;
  }
  // Array access functions GET1_, GET2_, GET3_
  if (t.length() > 5 && (t.substring(0, 5).equalsIgnoreCase("GET1_") ||
                          t.substring(0, 5).equalsIgnoreCase("GET2_") ||
                          t.substring(0, 5).equalsIgnoreCase("GET3_"))) return true;
  return false;
}
