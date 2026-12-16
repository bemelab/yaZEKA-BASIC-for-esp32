#include "Language.h"
#include "Variables.h"
#include "Commands.h"
#include "StringFunctions.h"
#include <cmath>
#include <cstdlib>

static int row, statement, offset;

void resetData(int start) {
  row = start;
  statement = offset = 0;
}

// DATA is independent of control flow. Walk the stored instructions once.
static String nextField() {
  for (; row < programSize; ++row, statement = 0) {
    const auto& source = listing[row];
    for (; statement < source.count; ++statement) {
      const auto& ins = source.code[statement];
      if (ins.op != CMD_DATA) continue;
      String fields = source.text.substring(ins.argument,ins.end);
      if (fields.length() != size_t(ins.end-ins.argument)) {
        runtimeError("Out of memory");
        return "";
      }
      int end = expressionSeparator(fields,offset,',');
      String value = fields.substring(offset,end);
      if (end == (int)fields.length()) { ++statement; offset = 0; }
      else offset = end+1;
      value.trim();
      if (!value.length()) runtimeError("Empty DATA field");
      return value;
    }
  }
  runtimeError("Out of DATA");
  return "";
}

void readData(const String& names) {
  int start = 0;
  while (!runtimeFailed) {
    int end = names.indexOf(',',start);
    String name = names.substring(start,end < 0 ? names.length() : end);
    name.trim();
    name.toUpperCase();
    if (!isValidVarName(name) || !checkWritableName(name)) return runtimeError("Invalid READ variable");
    String value = nextField();
    if (runtimeFailed) return;
    if (name.endsWith("$")) {
      if (value.length() < 2 || value.charAt(0) != '"' || value.indexOf('"',1) != int(value.length()-1))
        return runtimeError("Expected quoted DATA");
      setStringValue(name,value.substring(1,value.length()-1));
    } else {
      char* tail;
      double number = std::strtod(value.c_str(),&tail);
      if (*tail || !std::isfinite(number)) return runtimeError("Expected numeric DATA");
      setVariableValue(name,number);
    }
    if (end < 0) return;
    start = end + 1;
  }
}
