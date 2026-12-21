#include "Language.h"
#include "Expressions.h"
#include "Variables.h"
#include "StringFunctions.h"
#include <utility>

struct Definition {
  String name, parameter, body;
  bool active = false;
};
static Definition functions[16];
static int count, depth;

void resetFunctions() {
  // A cached FN call can become an array access when definitions disappear.
  if (count) clearExprCache();
  // ESP32 String move assignment may reuse the old buffer even for empty text.
  while (count) {
    Definition& f = functions[--count];
    releaseText(f.name);
    releaseText(f.parameter);
    releaseText(f.body);
    f.active = false;
  }
}

static int lookup(const String& name) {
  for (int i = 0; i < count; ++i) if (functions[i].name == name) return i;
  return -1;
}

bool definedFunction(const String& name) {
  return count && lookup(name) >= 0;
}

void defineFunction(const String& definition) {
  int open = definition.indexOf('(');
  int close = definition.indexOf(')');
  if (open < 3 || close <= open || !definition.substring(0,2).equalsIgnoreCase("FN"))
    return runtimeError("Expected DEF FNname(parameter)=expression");
  Definition f;
  String suffix = definition.substring(2,open);
  suffix.trim();
  suffix.toUpperCase();
  f.name = "FN" + suffix;
  f.parameter = definition.substring(open+1,close);
  f.parameter.trim();
  f.parameter.toUpperCase();
  int equal = close+1;
  while (isspace(definition.charAt(equal))) ++equal;
  if (definition.charAt(equal) != '=' || !suffix.length() || !isValidVarName(f.name) ||
      f.name.endsWith("$") || !isValidVarName(f.parameter) ||
      f.parameter.endsWith("$") || !checkWritableName(f.parameter))
    return runtimeError("Invalid DEF FN");
  f.body = definition.substring(equal+1);
  f.body.trim();
  if (!f.body.length()) return runtimeError("Missing function body");
  int i = lookup(f.name);
  if (i < 0) {
    if (count >= 16) return runtimeError("Function table full");
    i = count++;
  }
  functions[i] = std::move(f);
  clearExprCache();
}

double invokeFunction(const String& name, const String& text, int& cursor, int argumentEnd) {
  Definition& f = functions[lookup(name)];
  if (depth >= 3 || f.active) {
    runtimeError("Function nesting limit");
    return 0;
  }
  int end = argumentEnd >= 0 ? argumentEnd : expressionSeparator(text,cursor+1,',',true);
  if (runtimeFailed || text.charAt(end) != ')') {
    runtimeError("Expected one argument");
    return 0;
  }
  String argument = text.substring(cursor+1,end);
  cursor = end+1;
  ++depth;
  double value = evalExprFast(argument,isRadiansMode);
  int index = runtimeFailed ? -1 : getOrCreateVariable(f.parameter);
  if (index >= 0 && !variables[index].numDims) {
    double saved = variables[index].value;
    variables[index].value = value;
    f.active = true;
    value = evalExprFast(f.body,isRadiansMode);
    f.active = false;
    variables[index].value = saved;
  } else runtimeError("Invalid function parameter");
  --depth;
  return value;
}
