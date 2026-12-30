#include <cmath>
#include <cstring>
#include "Program.h"
#include "Execution.h"
#include "Precompile.h"
#include "Arrays.h"
#include "Language.h"
#include "Expressions.h"
#include "PostfixToken.h"
#include "Calculator.h"
#include "BasicConfig.h"
#include "Variables.h"
#include "StringFunctions.h"

// =================================================================
// TOKENIZED POSTFIX SYSTEM - No more string parsing!
// =================================================================
// Token types for postfix evaluation
enum PostfixTokenType : uint8_t {
  PT_NUMBER = 1,    // Literal number
  PT_VAR,           // Variable (index in varIndex)
  PT_PI, PT_E,      // Constants
  // Binary operators
  PT_ADD, PT_SUB, PT_MUL, PT_DIV, PT_MOD, PT_POW,
  PT_LT, PT_GT, PT_LE, PT_GE, PT_EQ, PT_NE,
  PT_AND, PT_OR, PT_XOR,
  // Unary functions (one argument)
  PT_SIN, PT_COS, PT_TAN, PT_ASIN, PT_ACOS, PT_ATAN, PT_ATN,
  PT_SIND, PT_COSD, PT_TAND, PT_ASIND, PT_ACOSD, PT_ATAND,
  PT_SEC, PT_CSC, PT_COT, PT_ASEC, PT_ACSC, PT_ACOT,
  PT_SECD, PT_CSCD, PT_COTD, PT_ASECD, PT_ACSCD, PT_ACOTD,
  PT_SINH, PT_COSH, PT_TANH, PT_ASINH, PT_ACOSH, PT_ATANH,
  PT_LN, PT_LOG, PT_LOG2, PT_EXP, PT_SQRT, PT_SQR,
  PT_ABS, PT_FLOOR, PT_CEIL, PT_ROUND, PT_INT, PT_FIX, PT_FRAC,
  PT_SGN, PT_NOT, PT_RND, PT_FACT, PT_MILLIS, PT_FRE,
  PT_RAD_CONV, PT_DEG_CONV,  // Conversions
  // Two-argument functions
  PT_MIN, PT_MAX, PT_HYPOT, PT_ATAN2, PT_ATAN2D, PT_POW_FUNC,
  // String functions that return numbers
  PT_LEN, PT_ASC, PT_VAL, PT_INSTR,
  // Array access
  PT_GET1, PT_GET2, PT_GET3, PT_INDEXED_VAR,
  PT_NEG, PT_CALL,
  PostfixBaseEnd  // Keep last. One past the last assigned base opcode.
};

static_assert(PostfixBaseEnd <= PostfixBankStart, "Base opcode overlaps a reserved bank");
static_assert(PT_NUMBER == 1 && PT_ADD == 5 && PT_CALL == 0x57, "Existing opcode changed");

// Compiled expression (tokenized postfix)
#define MAX_POSTFIX_TOKENS 32
enum class NumericOp : uint8_t {
  General, Copy, Binary, TruncateQuotient, ProductFirst, ProductLast, IndexedProduct
};

struct CompiledExpr {
  // Store doubles only for numeric literals, in evaluation order.
  // Expressions exceeding either cache capacity are streamed in full.
  double literals[MAX_POSTFIX_TOKENS / 2];
  PostfixToken tokens[MAX_POSTFIX_TOKENS];
  uint8_t count;
  bool compiled;
  bool constant;
  bool resultReady;
  bool resultRadians;
  NumericOp op;
};

// Cache of compiled expressions
#define MAX_COMPILED_EXPR 50
CompiledExpr compiledExprs[MAX_COMPILED_EXPR];
static int8_t compiledOwner[MAX_COMPILED_EXPR];
static int nextExpr = 0;
static int lastHit = -1;
static int previousHit = -1;
static_assert(MAX_EXPR_CACHE <= 128, "Compiled owner must fit in int8_t");


// Lookup function name to token type
uint8_t funcNameToToken(const String& name) {
  if (name == "RAD") return PT_RAD_CONV;
  if (name == "DEG") return PT_DEG_CONV;
  if (name == "SIN") return PT_SIN;
  if (name == "COS") return PT_COS;
  if (name == "TAN") return PT_TAN;
  if (name == "ASIN") return PT_ASIN;
  if (name == "ACOS") return PT_ACOS;
  if (name == "ATAN") return PT_ATAN;
  if (name == "ATN") return PT_ATN;
  if (name == "SIND") return PT_SIND;
  if (name == "COSD") return PT_COSD;
  if (name == "TAND") return PT_TAND;
  if (name == "ASIND") return PT_ASIND;
  if (name == "ACOSD") return PT_ACOSD;
  if (name == "ATAND") return PT_ATAND;
  if (name == "SEC") return PT_SEC;
  if (name == "CSC") return PT_CSC;
  if (name == "COT") return PT_COT;
  if (name == "ASEC") return PT_ASEC;
  if (name == "ACSC") return PT_ACSC;
  if (name == "ACOT") return PT_ACOT;
  if (name == "SECD") return PT_SECD;
  if (name == "CSCD") return PT_CSCD;
  if (name == "COTD") return PT_COTD;
  if (name == "ASECD") return PT_ASECD;
  if (name == "ACSCD") return PT_ACSCD;
  if (name == "ACOTD") return PT_ACOTD;
  if (name == "SINH") return PT_SINH;
  if (name == "COSH") return PT_COSH;
  if (name == "TANH") return PT_TANH;
  if (name == "ASINH") return PT_ASINH;
  if (name == "ACOSH") return PT_ACOSH;
  if (name == "ATANH") return PT_ATANH;
  if (name == "LN") return PT_LN;
  if (name == "LOG") return PT_LOG;
  if (name == "LOG2") return PT_LOG2;
  if (name == "EXP") return PT_EXP;
  if (name == "SQRT") return PT_SQRT;
  if (name == "SQR") return PT_SQR;
  if (name == "ABS") return PT_ABS;
  if (name == "FLOOR") return PT_FLOOR;
  if (name == "CEIL") return PT_CEIL;
  if (name == "ROUND") return PT_ROUND;
  if (name == "INT") return PT_INT;
  if (name == "FIX") return PT_FIX;
  if (name == "FRAC") return PT_FRAC;
  if (name == "SGN") return PT_SGN;
  if (name == "NOT") return PT_NOT;
  if (name == "RND") return PT_RND;
  if (name == "FACT") return PT_FACT;
  if (name == "FRE") return PT_FRE;
  if (name == "MILLIS") return PT_MILLIS;
  if (name == "MIN") return PT_MIN;
  if (name == "MAX") return PT_MAX;
  if (name == "HYPOT") return PT_HYPOT;
  if (name == "ATAN2") return PT_ATAN2;
  if (name == "ATAN2D") return PT_ATAN2D;
  if (name == "POW") return PT_POW_FUNC;
  return 0;  // Unknown
}

bool isRadiansMode = true;

// =================================================================
// FAST TOKENIZED POSTFIX EVALUATOR
// =================================================================
// Both cached and streamed instructions use the same token decoder.
static void decodeToken(const String& t, PostfixToken& tok, double& number, bool compiling = false, bool preparing = false) {
  // Check for number
  if (isDigit(t.charAt(0)) || t.charAt(0) == '.' ||
      (t.charAt(0) == '-' && t.length() > 1 && (isDigit(t.charAt(1)) || t.charAt(1) == '.'))) {
    tok.type = PT_NUMBER;
    number = t.toDouble();
  }
  // Constants
  else if (t.equalsIgnoreCase("PI")) { tok.type = PT_PI; }
  else if (t.equalsIgnoreCase("E") && t.length() == 1) { tok.type = PT_E; }
  // Variable
  else if (t.startsWith("VAR_")) {
    tok.type = PT_VAR;
    String varName = t.substring(4);
    tok.varIndex = compiling ? findVariable(varName) : getOrCreateVariable(varName);
    if (tok.varIndex < 0) return;
  }
  // Operators
  else if (t == "~") { tok.type = PT_NEG; }
  else if (t == "+") { tok.type = PT_ADD; }
  else if (t == "-") { tok.type = PT_SUB; }
  else if (t == "*") { tok.type = PT_MUL; }
  else if (t == "/") { tok.type = PT_DIV; }
  else if (t == "%") { tok.type = PT_MOD; }
  else if (t == "^") { tok.type = PT_POW; }
  else if (t == "<") { tok.type = PT_LT; }
  else if (t == ">") { tok.type = PT_GT; }
  else if (t == "<=") { tok.type = PT_LE; }
  else if (t == ">=") { tok.type = PT_GE; }
  else if (t == "=" || t == "==") { tok.type = PT_EQ; }
  else if (t == "<>" || t == "!=") { tok.type = PT_NE; }
  else if (t == "AND") { tok.type = PT_AND; }
  else if (t == "OR") { tok.type = PT_OR; }
  else if (t == "XOR") { tok.type = PT_XOR; }
  // Array access
  else if (t.startsWith("GET1_")) {
    tok.type = PT_GET1;
    String arrName = t.substring(5);
    tok.varIndex = findVariable(arrName);
    if (!compiling && tok.varIndex < 0) { runtimeError("Undefined array"); return; }
  }
  else if (t.startsWith("GET2_")) {
    tok.type = PT_GET2;
    String arrName = t.substring(5);
    tok.varIndex = findVariable(arrName);
    if (!compiling && tok.varIndex < 0) { runtimeError("Undefined array"); return; }
  }
  else if (t.startsWith("GET3_")) {
    tok.type = PT_GET3;
    String arrName = t.substring(5);
    tok.varIndex = findVariable(arrName);
    if (!compiling && tok.varIndex < 0) { runtimeError("Undefined array"); return; }
  }
  // Functions
  else {
    String ut = t;
    ut.toUpperCase();
    uint8_t ft = funcNameToToken(ut);
    if (ft != 0) {
      tok.type = ft;
    } else {
      if (!preparing) runtimeError("Invalid expression token");
    }
  }
}

// Recognize short arithmetic sequences once. Retain the original tokens so
// nested calls can still use the normal bounded operand stack.
static NumericOp numericOp(const CompiledExpr& ce) {
  const auto* t = ce.tokens;
  auto basic = [](uint8_t op) { return op >= PT_ADD && op <= PT_DIV; };
  auto sum = [](uint8_t op) { return op == PT_ADD || op == PT_SUB; };
  if (ce.count == 1 && t[0].type == PT_VAR) return NumericOp::Copy;
  if (ce.count == 6 && t[0].type == PT_INDEXED_VAR && t[1].type == PT_GET1 &&
      t[2].type == PT_VAR && t[3].type == PT_MUL && t[4].type == PT_VAR && sum(t[5].type))
    return NumericOp::IndexedProduct;
  if (ce.count < 3 || t[0].type != PT_VAR) return NumericOp::General;
  if (ce.count == 3 && (t[1].type == PT_VAR || t[1].type == PT_NUMBER) && basic(t[2].type))
    return NumericOp::Binary;
  if (t[1].type != PT_VAR) return NumericOp::General;
  if (ce.count == 4 && t[2].type == PT_DIV && (t[3].type == PT_INT || t[3].type == PT_FIX))
    return NumericOp::TruncateQuotient;
  if (ce.count == 5 && sum(t[4].type)) {
    if (t[2].type == PT_MUL && t[3].type == PT_VAR) return NumericOp::ProductFirst;
    if (t[2].type == PT_VAR && t[3].type == PT_MUL) return NumericOp::ProductLast;
  }
  return NumericOp::General;
}

// Reuse one literal cell per call. Offsets refer to the owning postfix string.
struct CallLayout {
  uint16_t open;
  uint16_t ends[3];
};
static_assert(sizeof(CallLayout) == sizeof(double), "Call layout must fit a literal");

// Internal, RAM-only bytecode. Literals use native doubles. Symbol operands
// reference the retained postfix spelling, never a previous runtime's slots.
static bool symbolOp(uint8_t type) {
  return type == PT_VAR || type == PT_GET1 || type == PT_GET2 || type == PT_GET3;
}

size_t encodeNumericPostfix(const String& postfix, uint8_t* out, size_t limit) {
  if (!limit || postfix.length() > 255) return 0;
  size_t used = 1;
  uint8_t count = 0, literals = 0;
  for (int start = 0; start < (int)postfix.length();) {
    if (count == MAX_POSTFIX_TOKENS || used >= limit || postfix.charAt(start) == '@') return 0;
    int end = postfix.indexOf(' ', start);
    if (end < 0) end = postfix.length();
    String word = postfix.substring(start,end);
    if (!word.length() || word.length() != size_t(end-start)) return 0;
    PostfixToken token{};
    double number = 0;
    if (word.startsWith("VAR_")) token.type = PT_VAR;
    else if (word.startsWith("GET1_")) token.type = PT_GET1;
    else if (word.startsWith("GET2_")) token.type = PT_GET2;
    else if (word.startsWith("GET3_")) token.type = PT_GET3;
    else decodeToken(word,token,number,true,true);
    if (!token.type) return 0;
    out[used++] = token.type;
    if (symbolOp(token.type)) {
      const int name = start + (token.type == PT_VAR ? 4 : 5);
      if (name >= end || used+2 > limit) return 0;
      out[used++] = uint8_t(name);
      out[used++] = uint8_t(end);
    } else if (token.type == PT_NUMBER) {
      if (++literals > MAX_POSTFIX_TOKENS/2 || used+sizeof(number) > limit) return 0;
      std::memcpy(out+used, &number, sizeof(number));
      used += sizeof(number);
    }
    ++count;
    start = end+1;
  }
  out[0] = count;
  return count && used <= 255 ? used : 0;
}

static void compilePostfix(const String& postfix, CompiledExpr& ce, const uint8_t* code) {
  ce.compiled = false;
  ce.constant = true;
  ce.resultReady = false;
  ce.count = 0;
  int start = 0, literalCount = 0;
  const int instructions = code ? *code++ : 0;
  while (code ? ce.count < instructions : start < (int)postfix.length()) {
    if (ce.count == MAX_POSTFIX_TOKENS) return;
    if (!code && postfix.charAt(start) == '@') {
      // A call is one operand, including spaces and nested parentheses.
      if (literalCount == MAX_POSTFIX_TOKENS / 2) return;
      const int open = postfix.indexOf('(', start + 1);
      if (open < 0 || open - start > 127 || postfix.length() > UINT16_MAX) return;
      CallLayout layout{};
      layout.open = static_cast<uint16_t>(open);
      int close = open;
      for (auto& end : layout.ends) {
        close = expressionSeparator(postfix, close + 1, ',', true);
        if (runtimeFailed) return;
        end = static_cast<uint16_t>(close);
        if (postfix.charAt(close) == ')') break;
      }
      // Invalid arity must still be diagnosed in execution order.
      if (postfix.charAt(close) != ')') return;
      if (!layout.ends[1] && close > open + 2) {
        const int first = open + 1;
        if (postfix.charAt(first) == '"' && postfix.indexOf('"', first + 1) == close - 1)
          layout.ends[2] = StringLiteral;
        else if (postfix.charAt(close - 1) == '$' && isValidVarName(postfix.substring(first, close)))
          layout.ends[2] = StringVariable;
      }
      ce.tokens[ce.count++] = {PT_CALL, static_cast<int8_t>(open - start)};
      std::memcpy(&ce.literals[literalCount++], &layout, sizeof(layout));
      ce.constant = false;
      start = close + 2;
      continue;
    }
    double number = 0;
    PostfixToken& token = ce.tokens[ce.count];
    if (code) {
      token.type = *code++;
      if (symbolOp(token.type)) {
        const int begin = *code++;
        const int end = *code++;
        token.varIndex = findPostfixVariable(postfix.c_str()+begin, end-begin);
      } else if (token.type == PT_NUMBER) {
        std::memcpy(&number, code, sizeof(number));
        code += sizeof(number);
      }
    } else {
      int end = postfix.indexOf(' ', start);
      if (end < 0) end = postfix.length();
      decodeToken(postfix.substring(start, end), token, number, true);
      start = end+1;
    }
    // Resolve unknown names in evaluation order. Compilation cannot create
    // variables or report an array error ahead of an earlier failing token.
    if (symbolOp(token.type) && token.varIndex < 0) return;
    if (runtimeFailed) return;
    switch (token.type) {
      case PT_VAR: case PT_GET1: case PT_GET2: case PT_GET3:
      case PT_RND: case PT_FRE: case PT_MILLIS:
      case PT_LEN: case PT_ASC: case PT_VAL: case PT_INSTR:
        ce.constant = false;
        break;
      default: break;
    }
    if (token.type == PT_NUMBER) {
      if (literalCount == MAX_POSTFIX_TOKENS / 2) return;
      ce.literals[literalCount++] = number;
    }
    // Preserve both indices without growing the token. Only compiled code
    // emits this pair. The array slot follows the subscript variable.
    if (token.type == PT_GET1 && ce.count && ce.tokens[ce.count-1].type == PT_VAR)
      ce.tokens[ce.count-1].type = PT_INDEXED_VAR;
    ++ce.count;
  }
  // Only reuse spare literal storage. Full expressions keep all their operands.
  if (literalCount == MAX_POSTFIX_TOKENS / 2) ce.constant = false;
  ce.op = numericOp(ce);
  ce.compiled = true;
}

// Nested numeric arguments use the free portion of the operand stack.
static int evalBase = 0;
static double evalStack[STACK_SIZE];
static int evalStackPtr = 0;

// Keep the numeric VM and its stack helpers in instruction RAM.
#ifdef ARDUINO_ARCH_ESP32
#define VM_HOT IRAM_ATTR
#else
#define VM_HOT
#endif
static void VM_HOT epush(double value) {
  if (runtimeFailed) return;
  if (!std::isfinite(value)) {
    runtimeError("Math domain or range error");
  } else if (evalStackPtr >= STACK_SIZE) {
    runtimeError("Expression stack overflow");
  } else {
    evalStack[evalStackPtr++] = value;
  }
}

static double VM_HOT epop() {
  if (evalStackPtr > evalBase) return evalStack[--evalStackPtr];
  runtimeError("Missing operand");
  return 0;
}

static double degreeAngle(double degrees) {
  return fmod(degrees, 360.0) * (PI_CONST / 180.0);
}

// Test exact poles in the input units before conversion loses quadrant
// information. An epsilon would also reject valid angles close to a pole.
static double guardedTrig(uint8_t op, double value, bool radians) {
  const bool degrees = !radians || op == PT_TAND || op == PT_SECD ||
                       op == PT_CSCD || op == PT_COTD;
  const double period = degrees ? 180.0 : PI_CONST;
  const double phase = fmod(fabs(value), period);
  const bool tanOp = op == PT_TAN || op == PT_TAND;
  const bool secOp = op == PT_SEC || op == PT_SECD;
  const bool cscOp = op == PT_CSC || op == PT_CSCD;
  if (phase == ((tanOp || secOp) ? period / 2 : 0.0)) return NAN;

  const double angle = degrees ? degreeAngle(value) : value;
  if (tanOp) return tan(angle);
  if (secOp) return 1.0 / cos(angle);
  if (cscOp) return 1.0 / sin(angle);
  return phase == period / 2 ? 0.0 : 1.0 / tan(angle);
}

#ifndef ARDUINO
int evaluatorRuns = 0;
int compiledCallRuns = 0;
#endif

// Nested arguments may miss the cache while the VM still needs the
// caller's postfix and instructions. Each instruction slot has two owners.
struct ActiveCall {
  const String* text;
  ActiveCall* previous;
};
static ActiveCall* activeCall;

static void pushStringCall(const String& postfix, int& cursor, const CallLayout* layout = nullptr) {
  const int open = layout ? layout->open : postfix.indexOf('(', cursor + 1);
  if (open < 0) {
    runtimeError("Invalid string call");
    return;
  }
  const String name = postfix.substring(cursor + 1, open);
  cursor = open;
  const int outerBase = evalBase;
  evalBase = evalStackPtr;
  ActiveCall frame{&postfix, activeCall};
  activeCall = &frame;
  const double result = definedFunction(name) ? invokeFunction(name,postfix,cursor,layout ? layout->ends[0] : -1) :
      numericStringCall(name, postfix, cursor, layout ? layout->ends : nullptr);
  activeCall = frame.previous;
  evalStackPtr = evalBase;
  evalBase = outerBase;
  if (runtimeFailed) return;
  if (!std::isfinite(result)) {
    runtimeError("Invalid numeric string result");
    return;
  }
  epush(result);
  if (postfix.charAt(cursor) == ' ') ++cursor;
}

// Stream uncached and long expressions without allocating an unbounded token array.
static double VM_HOT evaluate(const CompiledExpr* compiled, const String* postfix, bool isRad) {
#ifndef ARDUINO
  ++evaluatorRuns;
#endif
  evalStackPtr = evalBase;
  double v1, v2, res;
  int cursor = 0, literal = 0;
  while (!runtimeFailed && (compiled ? cursor < compiled->count : cursor < (int)postfix->length())) {
    PostfixToken token{};
    double number = 0;
    if (!compiled) {
      if (postfix->charAt(cursor) == '@') {
        pushStringCall(*postfix, cursor);
        continue;
      }
      int end = postfix->indexOf(' ', cursor);
      if (end < 0) end = postfix->length();
      decodeToken(postfix->substring(cursor, end), token, number);
      if (runtimeFailed) return NAN;
      cursor = end + 1;
    }
    const PostfixToken& t = compiled ? compiled->tokens[cursor++] : token;
    switch (t.type) {
      case PT_CALL: {
#ifndef ARDUINO
        ++compiledCallRuns;
#endif
        CallLayout layout;
        std::memcpy(&layout, &compiled->literals[literal++], sizeof(layout));
        int offset = layout.open - t.varIndex;
        pushStringCall(*postfix, offset, &layout);
        break;
      }
      case PT_NUMBER: epush(compiled ? compiled->literals[literal++] : number); break;
      case PT_PI: epush(PI_CONST); break;
      case PT_E: epush(E_CONST); break;
      case PT_VAR:
        if (!validVariableIndex(t.varIndex)) {
          runtimeError("Invalid variable index");
          return NAN;
        }
        epush(variables[t.varIndex].value);
        break;

      // Binary operators
      case PT_NEG: epush(-epop()); break;
      case PT_RAD_CONV: epush(epop() * (PI_CONST / 180.0)); break;
      case PT_DEG_CONV: epush(epop() * (180.0 / PI_CONST)); break;
      case PT_ADD: v2 = epop(); v1 = epop(); epush(v1 + v2); break;
      case PT_SUB: v2 = epop(); v1 = epop(); epush(v1 - v2); break;
      case PT_MUL: v2 = epop(); v1 = epop(); epush(v1 * v2); break;
      case PT_DIV: v2 = epop(); v1 = epop(); if (!v2) runtimeError("Division by zero"); else epush(v1 / v2); break;
      case PT_MOD: v2 = epop(); v1 = epop(); if (!v2) runtimeError("Division by zero"); else epush(fmod(v1, v2)); break;
      case PT_POW: v2 = epop(); v1 = epop(); epush(pow(v1, v2)); break;

      // Comparisons
      case PT_LT: v2 = epop(); v1 = epop(); epush(v1 < v2 ? 1 : 0); break;
      case PT_GT: v2 = epop(); v1 = epop(); epush(v1 > v2 ? 1 : 0); break;
      case PT_LE: v2 = epop(); v1 = epop(); epush(v1 <= v2 ? 1 : 0); break;
      case PT_GE: v2 = epop(); v1 = epop(); epush(v1 >= v2 ? 1 : 0); break;
      case PT_EQ: v2 = epop(); v1 = epop(); epush(v1 == v2 ? 1 : 0); break;
      case PT_NE: v2 = epop(); v1 = epop(); epush(v1 != v2 ? 1 : 0); break;

      // Logical
      case PT_AND: v2 = epop(); v1 = epop(); epush((v1 != 0 && v2 != 0) ? 1 : 0); break;
      case PT_OR: v2 = epop(); v1 = epop(); epush((v1 != 0 || v2 != 0) ? 1 : 0); break;
      case PT_XOR: v2 = epop(); v1 = epop(); epush(((v1 != 0) != (v2 != 0)) ? 1 : 0); break;

      // Trig (mode dependent)
      case PT_SIN: v1 = epop(); epush(isRad ? sin(v1) : sin(degreeAngle(v1))); break;
      case PT_COS: v1 = epop(); epush(isRad ? cos(v1) : cos(degreeAngle(v1))); break;
      case PT_ASIN: v1 = epop(); epush(isRad ? asin(v1) : asin(v1) * 180.0 / PI_CONST); break;
      case PT_ACOS: v1 = epop(); epush(isRad ? acos(v1) : acos(v1) * 180.0 / PI_CONST); break;
      case PT_ATAN: case PT_ATN: v1 = epop(); epush(isRad ? atan(v1) : atan(v1) * 180.0 / PI_CONST); break;

      // Trig (always degrees)
      case PT_SIND: v1 = epop(); epush(sin(degreeAngle(v1))); break;
      case PT_COSD: v1 = epop(); epush(cos(degreeAngle(v1))); break;
      case PT_ASIND: v1 = epop(); epush(asin(v1) * 180.0 / PI_CONST); break;
      case PT_ACOSD: v1 = epop(); epush(acos(v1) * 180.0 / PI_CONST); break;
      case PT_ATAND: v1 = epop(); epush(atan(v1) * 180.0 / PI_CONST); break;

      case PT_TAN: case PT_TAND: case PT_SEC: case PT_SECD:
      case PT_CSC: case PT_CSCD: case PT_COT: case PT_COTD:
        epush(guardedTrig(t.type, epop(), isRad));
        break;

      // Inverse reciprocal
      case PT_ASEC: v1 = epop(); epush(v1 == 0 ? NAN : (isRad ? acos(1.0/v1) : acos(1.0/v1) * 180.0 / PI_CONST)); break;
      case PT_ACSC: v1 = epop(); epush(v1 == 0 ? NAN : (isRad ? asin(1.0/v1) : asin(1.0/v1) * 180.0 / PI_CONST)); break;
      case PT_ACOT: v1 = epop(); epush(v1 == 0 ? (isRad ? PI_CONST/2 : 90.0) : (isRad ? atan(1.0/v1) : atan(1.0/v1) * 180.0 / PI_CONST)); break;
      case PT_ASECD: v1 = epop(); epush(v1 == 0 ? NAN : acos(1.0/v1) * 180.0 / PI_CONST); break;
      case PT_ACSCD: v1 = epop(); epush(v1 == 0 ? NAN : asin(1.0/v1) * 180.0 / PI_CONST); break;
      case PT_ACOTD: v1 = epop(); epush(v1 == 0 ? 90.0 : atan(1.0/v1) * 180.0 / PI_CONST); break;

      // Hyperbolic
      case PT_SINH: v1 = epop(); epush(sinh(v1)); break;
      case PT_COSH: v1 = epop(); epush(cosh(v1)); break;
      case PT_TANH: v1 = epop(); epush(tanh(v1)); break;
      case PT_ASINH: v1 = epop(); epush(asinh(v1)); break;
      case PT_ACOSH: v1 = epop(); epush(acosh(v1)); break;
      case PT_ATANH: v1 = epop(); epush(atanh(v1)); break;

      // Math
      case PT_LN: v1 = epop(); epush(log(v1)); break;
      case PT_LOG: v1 = epop(); epush(log10(v1)); break;
      case PT_LOG2: v1 = epop(); epush(log(v1) / log(2.0)); break;
      case PT_EXP: v1 = epop(); epush(exp(v1)); break;
      case PT_SQRT: case PT_SQR: v1 = epop(); epush(sqrt(v1)); break;
      case PT_ABS: v1 = epop(); epush(fabs(v1)); break;
      case PT_FLOOR: v1 = epop(); epush(floor(v1)); break;
      case PT_CEIL: v1 = epop(); epush(ceil(v1)); break;
      case PT_ROUND: v1 = epop(); epush(round(v1)); break;
      case PT_INT: v1 = epop(); epush(v1 >= 0 ? floor(v1) : ceil(v1)); break;
      case PT_FIX: v1 = epop(); epush(trunc(v1)); break;
      case PT_FRAC: v1 = epop(); epush(v1 - trunc(v1)); break;
      case PT_SGN: v1 = epop(); epush(v1 > 0 ? 1 : (v1 < 0 ? -1 : 0)); break;
      case PT_NOT: v1 = epop(); epush(v1 == 0 ? 1 : 0); break;
      case PT_RND: v1 = epop(); epush((double)random(10000) / 10000.0 * v1); break;
      case PT_FRE: epop(); epush(freeBytes()); break;
      case PT_MILLIS: epop(); epush((double)millis()); break;
      case PT_FACT: {
        int n = roundToInt(trunc(epop()));
        if (n < 0) epush(NAN);
        else if (n > 170) epush(INFINITY);
        else { res = 1; for (int j = 2; j <= n; j++) res *= j; epush(res); }
        break;
      }

      // Two-argument functions
      case PT_MIN: v2 = epop(); v1 = epop(); epush(v1 < v2 ? v1 : v2); break;
      case PT_MAX: v2 = epop(); v1 = epop(); epush(v1 > v2 ? v1 : v2); break;
      case PT_HYPOT: v2 = epop(); v1 = epop(); epush(hypot(v1, v2)); break;
      case PT_ATAN2: v2 = epop(); v1 = epop(); epush(isRad ? atan2(v1, v2) : atan2(v1, v2) * 180.0 / PI_CONST); break;
      case PT_ATAN2D: v2 = epop(); v1 = epop(); epush(atan2(v1, v2) * 180.0 / PI_CONST); break;
      case PT_POW_FUNC: v2 = epop(); v1 = epop(); epush(pow(v1, v2)); break;

      // A(J) can read J directly instead of pushing and popping it.
      case PT_INDEXED_VAR: {
        const int array = compiled->tokens[cursor++].varIndex;
        if (!validVariableIndex(t.varIndex) || !validVariableIndex(array)) {
          runtimeError("Invalid variable index");
          return NAN;
        }
        const int i = arrayIndex(variables[t.varIndex].value);
        if (runtimeFailed) return NAN;
        const Variable& v = variables[array];
        if (v.numDims != 1 || !v.arrayData || i >= v.totalSize) {
          runtimeError("Invalid array index or rank");
          return NAN;
        }
        epush(v.arrayData[i]);
        break;
      }
      case PT_GET1:
      case PT_GET2:
      case PT_GET3: {
        const int rank = t.type == PT_GET1 ? 1 : (t.type == PT_GET2 ? 2 : 3);
        int coords[3] = {};
        for (int i = rank - 1; i >= 0; --i) coords[i] = arrayIndex(epop());
        epush(readArray(t.varIndex, rank, coords));
        break;
      }

      default:
        runtimeError("Invalid expression token");
        break;
    }
  }

  if (runtimeFailed) return NAN;
  if (evalStackPtr != evalBase + 1) {
    runtimeError("Invalid expression");
    return NAN;
  }
  return epop();
}

#undef VM_HOT

double Calculator::evaluatePostfix(const String& postfix, bool isRad) {
  return evaluate(nullptr, &postfix, isRad);
}

#ifndef ARDUINO
int cacheProbes = 0;
#endif

static bool matches(int idx, const String& expr) {
#ifndef ARDUINO
  ++cacheProbes;
#endif
  return exprCache[idx].infix == expr;
}

// One-based links leave zero available as the empty bucket sentinel.
static uint8_t heads[128];
static uint8_t links[MAX_EXPR_CACHE];

static unsigned bucketOf(const String& expr) {
  uint32_t hash = 2166136261u;
  for (size_t i = 0; i < expr.length(); ++i)
    hash = (hash ^ static_cast<uint8_t>(expr.charAt(i))) * 16777619u;
  return hash & 127;
}

static void unlinkExpression(int idx) {
  uint8_t* link = &heads[bucketOf(exprCache[idx].infix)];
  while (*link && *link != idx + 1) link = &links[*link - 1];
  if (*link) *link = links[idx];
}

#ifdef YAZEKA_PROFILE
unsigned long long profileSlots, profileMisses, profileDynamic, profileFallback;
#endif

// Bindings stay valid until clearVariables also invalidates the expression cache.
// Check intermediate products separately to preserve range and rounding behavior.
static double arithmetic(const CompiledExpr& ce) {
#ifndef ARDUINO
  ++evaluatorRuns;
#endif
  const auto* t = ce.tokens;
  auto value = [t](int position) { return variables[t[position].varIndex].value; };
  double a = value(0);
  if (ce.op == NumericOp::Copy) return a;
  double b;
  if (ce.op == NumericOp::Binary || ce.op == NumericOp::TruncateQuotient) {
    b = t[1].type == PT_NUMBER ? ce.literals[0] : value(1);
    if (t[2].type == PT_DIV) {
      if (b == 0) {
        runtimeError("Division by zero");
        return NAN;
      }
      a /= b;
      if (ce.op == NumericOp::TruncateQuotient) a = trunc(a);
    } else if (t[2].type == PT_MUL) a *= b;
    else if (t[2].type == PT_ADD) a += b;
    else a -= b;
  } else {
    if (ce.op == NumericOp::IndexedProduct) {
      int i = arrayIndex(a);
      if (runtimeFailed) return NAN;
      const auto& array = variables[t[1].varIndex];
      if (array.numDims != 1 || !array.arrayData || i >= array.totalSize) {
        runtimeError("Invalid array index or rank");
        return NAN;
      }
      a = array.arrayData[i] * value(2);
      b = value(4);
    } else if (ce.op == NumericOp::ProductFirst) {
      a *= value(1);
      b = value(3);
    } else {
      b = value(1) * value(2);
    }
    if (!std::isfinite(a) || !std::isfinite(b)) {
      runtimeError("Math domain or range error");
      return NAN;
    }
    a = t[ce.count-1].type == PT_ADD ? a+b : a-b;
  }
  if (!std::isfinite(a)) runtimeError("Math domain or range error");
  return a;
}

static double BASIC_HOT evaluateSlot(int idx, bool isRad) {
#ifdef YAZEKA_PROFILE
  ++profileSlots;
#endif
  // Older entries sharing this slot still have their complete postfix text.
  const int slot = idx % MAX_COMPILED_EXPR;
  CompiledExpr& ce = compiledExprs[slot];
  if (compiledOwner[slot] != idx || !ce.compiled) {
#ifdef YAZEKA_PROFILE
    ++profileFallback;
#endif
    return calculator.evaluatePostfix(exprCache[idx].postfix, isRad);
  }
  if (ce.op != NumericOp::General && !evalBase) return arithmetic(ce);
  if (!ce.constant) return evaluate(&ce, &exprCache[idx].postfix, isRad);
  double& result = ce.literals[MAX_POSTFIX_TOKENS / 2 - 1];
  if (ce.resultReady && ce.resultRadians == isRad) return result;
  const double value = evaluate(&ce, nullptr, isRad);
  if (!runtimeFailed) {
    result = value;
    ce.resultRadians = isRad;
    ce.resultReady = true;
  }
  return value;
}

// Cache the full postfix text even if the compiled instruction buffer is too small.
static double evaluateNumeric(const String& expr, bool isRad) {
  // The same loop may run again without inserting its expressions.
  int idx = lastHit;
  unsigned bucket = 0;
  if (idx >= 0 && !matches(idx, expr)) idx = previousHit;
  if (idx < 0 || (idx != lastHit && !matches(idx, expr))) {
    bucket = bucketOf(expr);
    int link = heads[bucket];
    while (link && !matches(link - 1, expr)) link = links[link - 1];
    idx = link - 1;
  }
  if (idx < 0) {
    idx = nextExpr;
    bool dynamic = false;
    String postfix;
    const uint8_t* code = nullptr;
    if (programState != RUNNING || !precompiledPostfix(expr,postfix,&code))
      postfix = calculator.toPostfix(expr, &dynamic);
    if (runtimeFailed) return NAN;
    // Stream only a miss that would evict a live caller.
    for (auto frame = activeCall; frame; frame = frame->previous) {
      for (int owner = idx % MAX_COMPILED_EXPR; owner < MAX_EXPR_CACHE; owner += MAX_COMPILED_EXPR)
        if (frame->text == &exprCache[owner].postfix)
          return calculator.evaluatePostfix(postfix, isRad);
    }
#ifdef YAZEKA_PROFILE
    if (dynamic) ++profileDynamic;
#endif
#ifdef YAZEKA_PROFILE
    ++profileMisses;
#endif
    // Invalidate the key before replacing its text, including on allocation failure.
    if (exprCacheCount == MAX_EXPR_CACHE) {
      invalidatePreparedHints(idx);
      unlinkExpression(idx);
    }
    releaseText(exprCache[idx].infix);
    exprCache[idx].postfix = postfix;
    exprCache[idx].infix = expr;
    if (exprCache[idx].infix != expr || exprCache[idx].postfix != postfix) {
      clearExprCache();
      runtimeError("Out of memory");
      return NAN;
    }
    const int slot = idx % MAX_COMPILED_EXPR;
    compiledOwner[slot] = idx;
    compilePostfix(postfix, compiledExprs[slot], code);
    if (runtimeFailed) {
      clearExprCache();
      return NAN;
    }
    links[idx] = heads[bucket];
    heads[bucket] = idx + 1;
    if (exprCacheCount < MAX_EXPR_CACHE) ++exprCacheCount;
    nextExpr = (idx + 1) % MAX_EXPR_CACHE;
  }
  if (idx != lastHit) {
    previousHit = lastHit;
    lastHit = idx;
  }
  return evaluateSlot(idx, isRad);
}

// Fast expression evaluation (uses compiled if available)
double evalExprFast(const String& expr, bool isRad) {
  if (runtimeFailed) return NAN;
  return evaluateNumeric(expr, isRad);
}

// Prepared entries own these hints. Both eviction and CLEAR invalidate them.
double BASIC_HOT evalPrepared(const String& expr, int8_t& hint) {
  if (runtimeFailed) return NAN;
  if (hint >= 0)
    return evaluateSlot(hint, isRadiansMode);
  const double value = evaluateNumeric(expr, isRadiansMode);
  hint = !runtimeFailed && lastHit >= 0 && matches(lastHit, expr) ? lastHit : -1;
  return value;
}

void clearExprCache() {
  invalidatePreparedHints(-1);
  // A failed compilation can also leave text in the first unused slot.
  for (int i = 0; i < MAX_EXPR_CACHE && i <= exprCacheCount; ++i) {
    releaseText(exprCache[i].infix);
    releaseText(exprCache[i].postfix);
  }
  for (auto& head : heads) head = 0;
  previousHit = lastHit = -1;
  nextExpr = 0;
  exprCacheCount = 0;
}
