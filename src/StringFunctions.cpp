#include <cstdlib>
#include "Program.h"
#include "Console.h"
#include <cmath>
#include "StringFunctions.h"
#include "Variables.h"
#include "Expressions.h"

// =================================================================
// CPC BASIC STRING FUNCTIONS
// =================================================================
// LEFT$(s$, n) - leftmost n characters
String strLEFT(String s, int n) {
  if (n <= 0) return "";
  if (n >= (int)s.length()) return s;
  return s.substring(0, n);
}

// RIGHT$(s$, n) - rightmost n characters
String strRIGHT(String s, int n) {
  if (n <= 0) return "";
  if (n >= (int)s.length()) return s;
  return s.substring(s.length() - n);
}

// MID$(s$, start, len) - substring (1-based index like CPC)
String strMID(String s, int start, int len = -1) {
  if (start < 1) start = 1;
  start--;  // Convert to 0-based
  if (start >= (int)s.length()) return "";
  if (len < 0) return s.substring(start);
  if (len >= (int)s.length() - start) return s.substring(start);
  return s.substring(start, start + len);
}

// LEN(s$) - string length
int strLEN(const String& s) {
  return s.length();
}

// ASC(s$) - ASCII code of first character
int strASC(const String& s) {
  if (s.length() == 0) return 0;
  return (unsigned char)s.charAt(0);
}

// CHR$(n) - character from ASCII code
String strCHR(int n) {
  if (n <= 0 || n > 255) return "";
  char c = (char)n;
  return String(c);
}

// VAL(s$) - convert string to number
double strVAL(String s) {
  s.trim();
  // Match the console on both platforms. VAL consumes the numeric prefix.
  char* end = nullptr;
  double value = strtod(s.c_str(), &end);
  return end == s.c_str() ? 0 : value;
}

// STR$(n) - convert number to string
String strSTR(double n) {
  if (n == floor(n) && fabs(n) < 1e9) {
    return String((long)n);
  }
  return String(n, 6);
}

// INSTR(s$, search$) or INSTR(start, s$, search$) - find substring (1-based)
int strINSTR(String s, String search, int start = 1) {
  if (start < 1) start = 1;
  start--;  // Convert to 0-based
  int pos = s.indexOf(search, start);
  return (pos < 0) ? 0 : pos + 1;  // Return 1-based or 0 if not found
}

// UPPER$(s$) - convert to uppercase
String strUPPER(String s) {
  s.toUpperCase();
  return s;
}

// LOWER$(s$) - convert to lowercase
String strLOWER(String s) {
  s.toLowerCase();
  return s;
}

// STRING$(n, char$) or STRING$(n, code) - repeat character
String strSTRING(int n, String c) {
  if (n <= 0) return "";
  if (n > MAX_STRING_LEN) { runtimeError("String too long"); return ""; }
  String result = "";
  if (!result.reserve(n)) { runtimeError("Out of memory"); return ""; }
  char ch = (c.length() > 0) ? c.charAt(0) : ' ';
  for (int i = 0; i < n; i++) result += ch;
  return result;
}

// SPACE$(n) - n spaces
String strSPACE(int n) {
  if (n <= 0) return "";
  if (n > MAX_STRING_LEN) { runtimeError("String too long"); return ""; }
  String result = "";
  if (!result.reserve(n)) { runtimeError("Out of memory"); return ""; }
  for (int i = 0; i < n; i++) result += ' ';
  return result;
}

// HEX$(n) - convert to hexadecimal string
String strHEX(int n) {
  return String(n, HEX);
}

// BIN$(n) - convert to binary string
String strBIN(int n) {
  return String(n, BIN);
}

// Find a separator outside quoted text and nested calls. The closing
// parenthesis of the current call belongs to the caller.
#ifndef ARDUINO
int argumentScans = 0;
int stringTermScans = 0;
#endif

int expressionSeparator(const String& text, int start, char delimiter, bool inCall) {
#ifndef ARDUINO
  if (inCall && delimiter == ',') ++argumentScans;
#endif
  int depth = 0;
  bool quoted = false;
  for (int i = start; i < (int)text.length(); ++i) {
    char c = text.charAt(i);
    if (c == '"') quoted = !quoted;
    else if (!quoted) {
      if (c == '(') ++depth;
      else if (c == ')') {
        if (depth == 0 && inCall) return i;
        if (--depth < 0) break;
      } else if (!depth && c == delimiter) return i;
    }
  }
  if (quoted || depth || inCall) runtimeError("Unbalanced string expression");
  return text.length();
}

static int arguments(const String& text, int& cursor, String (&args)[3], const uint16_t* ends = nullptr) {
  int count = 0;
  while (count < 3) {
    int start = ++cursor;
    cursor = ends ? ends[count] : expressionSeparator(text, start, ',', true);
    if (runtimeFailed) return 0;
    args[count] = text.substring(start, cursor);
    args[count].trim();
    if (!args[count].length()) break;
    ++count;
    if (text.charAt(cursor) == ')') {
      ++cursor;
      return count;
    }
  }
  runtimeError("Invalid function arguments");
  return 0;
}

static bool stringResult(const String& expr) {
  if (expr.charAt(0) == '"') return true;
  int i = 0;
  while (i < (int)expr.length() && isalnum(expr.charAt(i))) ++i;
  return expr.charAt(i) == '$';
}

static int integerArg(const String& expr) {
  return roundToInt(trunc(evalExprFast(expr, isRadiansMode)));
}

static String stringTerm(String term) {
#ifndef ARDUINO
  ++stringTermScans;
#endif
  term.trim();
  if (term.length() >= 2 && term.charAt(0) == '"' &&
      term.indexOf('"', 1) == (int)term.length() - 1) {
    if (term.length() - 2 > MAX_STRING_LEN) {
      runtimeError("String too long");
      return "";
    }
    return term.substring(1, term.length() - 1);
  }
  if (term.endsWith("$") && isValidVarName(term)) return getStringValue(term);
  int cursor = term.indexOf('(');
  if (cursor <= 0) {
    runtimeError("Expected string expression");
    return "";
  }
  String name = term.substring(0, cursor);
  name.trim();
  name.toUpperCase();
  String a[3];
  int n = arguments(term, cursor, a);
  if (runtimeFailed) return "";
  if (cursor != (int)term.length()) {
    runtimeError("Invalid string expression");
    return "";
  }
  if (n == 1) {
    if (name == "UPPER$") return strUPPER(evalStringExpr(a[0]));
    if (name == "LOWER$") return strLOWER(evalStringExpr(a[0]));
    if (name == "STR$") return strSTR(evalExprFast(a[0], isRadiansMode));
    if (name == "CHR$") return strCHR(integerArg(a[0]));
    if (name == "SPACE$") return strSPACE(integerArg(a[0]));
    if (name == "HEX$") return strHEX(integerArg(a[0]));
    if (name == "BIN$") return strBIN(integerArg(a[0]));
  }
  if (n == 2 && name == "STRING$") {
    int size = integerArg(a[0]);
    if (size > MAX_STRING_LEN) { runtimeError("String too long"); return ""; }
    String ch = stringResult(a[1]) ? evalStringExpr(a[1]) : strCHR(integerArg(a[1]));
    return strSTRING(size, ch);
  }
  if ((n == 2 && (name == "LEFT$" || name == "RIGHT$" || name == "MID$")) ||
      (n == 3 && name == "MID$")) {
    String value = evalStringExpr(a[0]);
    int pos = integerArg(a[1]);
    if (name == "LEFT$") return strLEFT(value, pos);
    if (name == "RIGHT$") return strRIGHT(value, pos);
    return strMID(value, pos, n == 3 ? integerArg(a[2]) : -1);
  }
  runtimeError("Invalid string function or argument count");
  return "";
}

static int nesting = 0;
struct CallDepth {
  CallDepth() {
    if (++nesting > MAX_STRING_DEPTH) runtimeError("String nesting limit exceeded");
  }
  ~CallDepth() { --nesting; }
};

String evalStringExpr(String expr) {
  CallDepth guard;
  String result;
  int start = 0;
  while (!runtimeFailed) {
    int end = expressionSeparator(expr, start, '+');
    if (runtimeFailed) break;
    String term = stringTerm(expr.substring(start, end));
    if (runtimeFailed) break;
    if (term.length() > MAX_STRING_LEN - result.length()) {
      runtimeError("String too long");
      break;
    }
    size_t expected = result.length() + term.length();
    result += term;
    if (result.length() != expected) { runtimeError("Out of memory"); break; }
    if (end == (int)expr.length()) return result;
    start = end + 1;
  }
  return "";
}

double numericStringCall(const String& name, const String& input, int& cursor, const uint16_t* ends) {
  CallDepth guard;
  if (runtimeFailed) return NAN;
  if (ends && !ends[1] && ends[2] && name != "INSTR") {
    CallDepth termDepth;
    if (runtimeFailed) return NAN;
    const bool literal = ends[2] == StringLiteral;
    const int begin = cursor + 1 + literal;
    const int length = ends[0] - literal - begin;
    cursor = ends[0] + 1;
    if (literal && length > MAX_STRING_LEN) {
      runtimeError("String too long");
      return NAN;
    }
    String value = input.substring(begin, begin + length);
    if (value.length() != size_t(length)) {
      runtimeError("Out of memory");
      return NAN;
    }
    // Read the current value in place. No reference survives this call.
    int index = literal ? -1 : findVariable(value);
    if (!literal && index < 0) index = getOrCreateVariable(value);
    if (!literal && index < 0) return NAN;
    const String& current = literal ? value : variables[index].strValue;
    if (name == "LEN") return strLEN(current);
    if (name == "ASC") return strASC(current);
    if (name == "VAL") return strVAL(current);
    runtimeError("Invalid function arguments");
    return NAN;
  }
  String a[3];
  int n = arguments(input, cursor, a, ends);
  if (n == 1 && name != "INSTR") {
    String value = evalStringExpr(a[0]);
    if (name == "LEN") return strLEN(value);
    if (name == "ASC") return strASC(value);
    if (name == "VAL") return strVAL(value);
  }
  if (name == "INSTR" && (n == 2 || n == 3)) {
    int start = n == 3 ? integerArg(a[0]) : 1;
    String value = evalStringExpr(a[n-2]);
    String search = evalStringExpr(a[n-1]);
    return strINSTR(value, search, start);
  }
  runtimeError("Invalid function arguments");
  return NAN;
}

void printExpressions(const String& args) {
  if (!args.length()) {
    Serial.println();
    return;
  }
  int start = 0;
  while (start < (int)args.length()) {
    int end = expressionSeparator(args, start, ';');
    if (runtimeFailed) return;
    String expr = args.substring(start, end);
    expr.trim();
    if (stringResult(expr)) {
      String value = evalStringExpr(expr);
      if (runtimeFailed) return;
      Serial.print(value);
    } else if (expr.length()) {
      double value = evalExprFast(expr, isRadiansMode);
      if (runtimeFailed) return;
      printNumber(value);
      if (runtimeFailed) return;
    }
    if (end == (int)args.length()) Serial.println();
    start = end + 1;
  }
}
