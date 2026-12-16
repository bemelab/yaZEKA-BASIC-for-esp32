#include "Language.h"
#include "Commands.h"
#include "Console.h"
#include "Variables.h"
#include <limits.h>
#include <utility>

double freeBytes() {
#ifdef ARDUINO_ARCH_ESP32
  return ESP.getFreeHeap();
#else
  return 0;
#endif
}

static void showVariables() {
  for (int i = 0; validVariableIndex(i); ++i) {
    const Variable& v = variables[i];
    Serial.print(v.name);
    if (v.numDims) {
      Serial.print("(");
      for (int j = 0; j < v.numDims; ++j) {
        if (j) Serial.print(",");
        Serial.print(v.dims[j]-1);
      }
      Serial.println(")");
    } else {
      Serial.print(" = ");
      if (v.name.endsWith("$")) Serial.println(v.strValue);
      else { printNumber(v.value); Serial.println(); }
    }
  }
}

static void rangeCommand(bool remove, const String& args) {
  int first = 1, last = INT_MAX;
  int dash = args.indexOf('-');
  if (args == "-" || (remove && !args.length())) return runtimeError("Missing line range");
  if (dash < 0) {
    if (args.length()) first = last = parseLineNumber(args);
  } else {
    if (dash) first = parseLineNumber(args.substring(0,dash));
    if (dash+1 < (int)args.length()) last = parseLineNumber(args.substring(dash+1));
  }
  if (runtimeFailed) return;
  if (first > last) return runtimeError("Invalid line range");
  if (remove) {
    int old = programSize;
    listing.erase(first,last);
    if (old != programSize) resetLanguage();
  } else {
    for (int i = listing.lower(first); i < programSize && lineNumbers[i] <= last; ++i) {
      Serial.print(lineNumbers[i]);
      Serial.print(" ");
      Serial.println(programLines[i]);
    }
  }
}

static bool appendSpan(String& out, const String& text, int start, int end) {
  const size_t expected = out.length() + end - start;
  for (int i = start; i < end; ++i) out += text.charAt(i);
  if (out.length() == expected) return true;
  runtimeError("Out of memory");
  return false;
}

// Only rewrite operands identified by the compiler. Preserve quotes and comments.
static bool rewrite(const SourceLine& row, String& out, int first, int step) {
  const String& text = row.text;
  int copied = 0;
  for (int i = 0; i < row.count; ++i) {
    const Instruction& ins = row.code[i];
    int pos = ins.argument;
    if (ins.op == CMD_ON) {
      String args = text.substring(pos,ins.end);
      int at = findKeyword(args,"GOSUB");
      if (at >= 0) pos += at + 5;
      else {
        at = findKeyword(args,"GOTO");
        if (at < 0) { runtimeError("Invalid ON"); return false; }
        pos += at + 4;
      }
    } else if (ins.op != CMD_GOTO && ins.op != CMD_GOSUB && ins.op != CMD_RESTORE) continue;
    while (true) {
      while (pos < ins.end && isspace(text.charAt(pos))) ++pos;
      if (pos == ins.end && ins.op == CMD_RESTORE) break;
      int start = pos;
      while (pos < ins.end && isDigit(text.charAt(pos))) ++pos;
      int index = findLineIndex(parseLineNumber(text.substring(start,pos)));
      if (index < 0) { runtimeError("Undefined line"); return false; }
      if (!appendSpan(out,text,copied,start)) return false;
      String number(first+step*index);
      if (!number.length() || !appendSpan(out,number,0,number.length())) {
        runtimeError("Out of memory");
        return false;
      }
      copied = pos;
      while (pos < ins.end && isspace(text.charAt(pos))) ++pos;
      if (pos == ins.end) break;
      if (ins.op != CMD_ON || text.charAt(pos++) != ',') {
        runtimeError("Invalid target");
        return false;
      }
    }
  }
  return appendSpan(out,text,copied,text.length());
}

static void renumber(const String& args) {
  int comma = args.indexOf(',');
  int first = args.length() ? parseLineNumber(args.substring(0,comma < 0 ? args.length() : comma)) : 10;
  int step = comma < 0 ? 10 : parseLineNumber(args.substring(comma+1));
  if (runtimeFailed || !programSize) return;
  if ((INT_MAX-first)/step < programSize-1) return runtimeError("Line number overflow");
  Listing staged;
  for (int i = 0; i < programSize; ++i) {
    String out;
    if (!rewrite(listing[i],out,first,step)) return;
    int number = first+i*step;
    if (out.length()+1+String(number).length() > MAX_INPUT_LENGTH)
      return runtimeError("Input line too long");
    if (!staged.put(number,std::move(out))) return;
  }
  listing.exchange(staged);
  resetLanguage();
}

bool editorCommand(const String& command, const String& args) {
  const bool save = command.equalsIgnoreCase("SAVE");
  const bool remove = command.equalsIgnoreCase("DELETE");
  const bool renum = command.equalsIgnoreCase("RENUM");
  const bool clear = command.equalsIgnoreCase("CLEAR");
  const bool cont = command.equalsIgnoreCase("CONT");
  const bool vars = command.equalsIgnoreCase("VARS");
  const bool fre = command.equalsIgnoreCase("FRE") || command.equalsIgnoreCase("FRE()");
  if (command.equalsIgnoreCase("LIST")) rangeCommand(false,args);
  else if (save || command.equalsIgnoreCase("LOAD") || remove || renum || clear || cont || vars || fre) {
    if (programState != IDLE) Serial.println("Use BREAK first");
    else if ((clear || cont || vars || fre) && args.length()) runtimeError("Unexpected command argument");
    else if (clear) clearRuntime();
    else if (cont) continueProgram();
    else if (vars) showVariables();
    else if (fre) Serial.println((int)freeBytes());
    else if (renum) renumber(args);
    else if (remove) rangeCommand(true,args);
    else storageCommand(save,args);
  } else return false;
  return true;
}
