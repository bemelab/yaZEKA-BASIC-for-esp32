#include "StringFunctions.h"
#include <cstdio>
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
#ifndef ARDUINO
int floatingFormats = 0;
#endif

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

static String invalid(const char* message = "Invalid expression") {
  runtimeError(message);
  return "";
}

static int arity(const String& name) {
  if (name == "MIN" || name == "MAX" || name == "HYPOT" ||
      name == "ATAN2" || name == "ATAN2D" || name == "POW") return 2;
  return 1;
}

String Calculator::toPostfix(String input, bool* dynamic) {
  input.replace("\xCF\x80", "pi");
  input.trim();
  std::unique_ptr<String[]> ops(new (std::nothrow) String[STACK_SIZE]);
  if (!ops) return invalid("Out of memory");
  int top = 0;
  auto push = [&](const String& op) {
    if (top == STACK_SIZE) runtimeError("Operator stack overflow");
    else ops[top++] = op;
  };
  // Each pair of parentheses owns its own argument count.
  uint8_t args[STACK_SIZE] = {};
  int depth = 0;
  String out;
  bool needValue = true;
  int i = 0;
  const int length = input.length();
  while (i < length && !runtimeFailed) {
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
      out += input.substring(start, i) + " ";
      needValue = false;
      continue;
    }

    String op;
    if (isAlpha(c)) {
      int start = i++;
      while (i < length && isalnum(input.charAt(i))) ++i;
      String name = input.substring(start, i);
      name.toUpperCase();
      while (i < length && isspace(input.charAt(i))) ++i;
      if (name == "AND" || name == "OR" || name == "XOR") {
        op = name;
      } else {
        if (!needValue) return invalid();
        bool call = input.charAt(i) == '(';
        if (name == "PI" || name == "E") out += name + " ";
        else if (name == "MILLIS" && !call) out += "0 MILLIS ";
        else if (call && (name == "LEN" || name == "ASC" || name == "VAL" || name == "INSTR")) {
          // Resolve before starting the postfix VM. Nested numeric arguments can
          // use the same VM, and mutable string values must never be cached.
          if (dynamic) *dynamic = true;
          double value = numericStringCall(name, input, i);
          if (runtimeFailed) return "";
          if (!std::isfinite(value)) return invalid("Invalid numeric string result");
          char literal[32];
          if (name == "VAL") {
#ifndef ARDUINO
            ++floatingFormats;
#endif
            snprintf(literal, sizeof(literal), "%.17g ", value);
          } else {
            // LEN, ASC and INSTR return bounded integers.
            snprintf(literal, sizeof(literal), "%d ", static_cast<int>(value));
          }
          out += literal;
        }
        else if (isFunc(name)) {
          if (!call && arity(name) != 1) return invalid();
          push(name);
          continue;
        } else if (!isValidVarName(name)) return invalid();
        else if (call) {
          push("ARRAY_" + name);
          continue;
        } else out += "VAR_" + name + " ";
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
      while (top && ops[top-1] != "(") out += ops[--top] + " ";
      if (!top) return invalid();
      if (c == ',') {
        if (needValue || args[depth-1] >= MAX_DIMENSIONS) return invalid();
        ++args[depth-1];
        needValue = true;
      } else {
        --top;
        int count = args[--depth];
        String fn = top ? ops[top-1] : String();
        if (needValue) {
          if (fn != "MILLIS" || count != 1) return invalid();
          out += "0 ";
        }
        if (fn.startsWith("ARRAY_")) {
          --top;
          out += String("GET") + String(count) + "_" + fn.substring(6) + " ";
        } else if (isFunc(fn)) {
          if (count != arity(fn)) return invalid();
          out += ops[--top] + " ";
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
      out += ops[--top] + " ";
    }
    push(op);
    needValue = true;
  }
  if (runtimeFailed) return "";
  if (depth || needValue) return invalid();
  while (top) out += ops[--top] + " ";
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
                     "FACT", "HYPOT", "ATAN2", "ATAN2D", "LOG2", "POW", "MILLIS",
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
