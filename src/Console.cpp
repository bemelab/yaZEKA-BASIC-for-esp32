#include <cmath>
#include <cstdio>
#include "Language.h"
#include "Transfer.h"
#include "Auth.h"
#include "Execution.h"
#include "Console.h"
#include "Program.h"
#include "Commands.h"
#include "Expressions.h"
#include "Calculator.h"
#include "Variables.h"
#include "Arrays.h"
#include "StringFunctions.h"

void printNumber(double value) {
  // Arduino-ESP32 Print::printFloat emits "ovf" beyond this magnitude.
  if (std::fabs(value) <= 4294967040.0) {
    Serial.print(value, printPrecision);
    return;
  }
  // At most 16 integer digits and 15 fractional digits, plus sign and point.
  char text[40];
  const char* format = std::fabs(value) <= 9007199254740992.0 ? "%.*f" : "%.*e";
  const int length = std::snprintf(text, sizeof(text), format, printPrecision, value);
  if (length < 0 || length >= (int)sizeof(text)) {
    runtimeError("Numeric output error");
    return;
  }
  Serial.print(text);
}

static String inputBuffer = "";
static const char* discardReason = nullptr;

bool isProgramLineStart(String s) {
  s.trim();
  if (s.length() == 0) return false;
  int i = 0;
  while (i < s.length() && isDigit(s.charAt(i))) {
    i++;
  }
  if (i == 0) return false;
  if (i < s.length() && s.charAt(i) == '.') return false;
  if (i == s.length()) return true;
  return s.charAt(i) == ' ';
}

void executeImmediate(String line) {
  runtimeFailed = false;
  String safeLine = line;
  safeLine.trim();
  if (safeLine.length() == 0) return;

  // Handle ' as comment
  if (safeLine.startsWith("'")) return;

  // Strip inline comments (but not in quotes)
  int apoPos = -1;
  bool inQuote = false;
  for (int i = 0; i < safeLine.length(); i++) {
    if (safeLine.charAt(i) == '"') inQuote = !inQuote;
    if (!inQuote && safeLine.charAt(i) == '\'') {
      apoPos = i;
      break;
    }
  }
  if (apoPos != -1) {
    safeLine = safeLine.substring(0, apoPos);
    safeLine.trim();
  }
  if (safeLine.length() == 0) return;

  String command, args;
  int firstSpace = safeLine.indexOf(' ');
  if (firstSpace != -1) {
    command = safeLine.substring(0, firstSpace);
    args = safeLine.substring(firstSpace + 1);
    if (args.length() + firstSpace + 1 != safeLine.length()) {
      runtimeError("Out of memory");
      return;
    }
  } else {
    command = safeLine;
    args = "";
  }

  args.trim();
  if (editorCommand(command,args)) return;
  if (args.length() && (command.equalsIgnoreCase("RAD") || command.equalsIgnoreCase("DEG") ||
                        command.equalsIgnoreCase("NEW") || command.equalsIgnoreCase("BREAK") ||
                        command.equalsIgnoreCase("RUN") ||
                        command.equalsIgnoreCase("HELP") || command.equalsIgnoreCase("HEAP"))) {
    runtimeError("Unexpected command argument");
    return;
  }
  if (command.equalsIgnoreCase("LET")) {
    executeAssignment(args, true);
  } else if (command.equalsIgnoreCase("BREAK")) {
    if (programState != IDLE) breakProgram();
  } else if (command.equalsIgnoreCase("PRINT")) {
    printExpressions(args);
  } else if (command.equalsIgnoreCase("RUN")) {
    startProgram();
  } else if (command.equalsIgnoreCase("NEW")) {
    newProgram();
#ifdef ARDUINO_ARCH_ESP32
  } else if (command.equalsIgnoreCase("HEAP")) {
    Serial.print("Free bytes: ");
    Serial.print(ESP.getFreeHeap());
    Serial.print(" Largest block: ");
    Serial.println(ESP.getMaxAllocHeap());
#endif
  } else if (command.equalsIgnoreCase("HELP")) {
    Serial.println("=== yaZEKA BASIC HELP ===");
    Serial.println("Commands: RUN, LIST, DISASM, NEW, BREAK, HELP, HEAP, FRE, VARS, CLEAR, CONT");
    Serial.println("Transfer: ECHO, INFO, SIZE, CRC32, VERIFY, UPLOAD");
    Serial.println("Editor: DELETE, RENUM, SAVE, LOAD");
    Serial.println("Program: STOP, DATA, READ, RESTORE, ON, DO, LOOP, UNTIL, DEF FN");
    Serial.println("Statements: LET, PRINT, INPUT, GOTO, GOSUB, RETURN");
    Serial.println("Control: IF/THEN/ELSE, FOR/TO/STEP/NEXT, WHILE/WEND");
    Serial.println("Arrays: DIM A(n), DIM B(x,y), DIM C(x,y,z) (inclusive bounds)");
    Serial.println("Math: SIN COS TAN ASIN ACOS ATAN SQRT LOG EXP ABS");
    Serial.println("      INT SGN RND MIN MAX POW FACT MILLIS");
    Serial.println("String: LEFT$ RIGHT$ MID$ LEN ASC CHR$ STR$ VAL");
    Serial.println("        UPPER$ LOWER$ INSTR STRING$ SPACE$ HEX$ BIN$");
    Serial.println("Operators: + - * / ^ % AND OR XOR NOT < > <= >= = <>");
    Serial.println("Modes: RAD, DEG, PREC n");
    Serial.println("Use : to separate statements on one line");
    Serial.println("Use \\ or newline to paste multiple lines");
  } else if (command.equalsIgnoreCase("RANDOMIZE")) {
    executeRandomize(args);
    if (!runtimeFailed) Serial.println("Randomized.");
  } else if (command.equalsIgnoreCase("RAD")) {
    isRadiansMode = true;
    Serial.println("Radian Mode.");
  } else if (command.equalsIgnoreCase("DEG")) {
    isRadiansMode = false;
    Serial.println("Degree Mode.");
  } else if (command.equalsIgnoreCase("PREC")) {
    if (!setPrecision(args)) return;
    Serial.print("Precision: ");
    Serial.println(printPrecision);
  } else if (command.equalsIgnoreCase("DIM")) {
    if (executeDim(args)) {
      Serial.print("DIM ");
      Serial.println(args);
    }
  } else {
    const int eq = expressionSeparator(safeLine, 0, '=', false);
    if (runtimeFailed) return;
    if (eq > 0 && eq < (int)safeLine.length() && isAlpha(safeLine.charAt(0)) &&
        String("<>!").indexOf(safeLine.charAt(eq - 1)) < 0) {
      executeAssignment(safeLine, true);
      return;
    }
    double result = evalExprFast(safeLine, isRadiansMode);
    if (runtimeFailed) return;
    printNumber(result);
    Serial.println();
  }
}

// Handle transfer frames before splitting pasted BASIC commands.
// Read only existing instructions and cache entries. Never link or evaluate here.
static const char* opcodeName(uint8_t op) {
  switch (op) {
    case CMD_UNKNOWN: return "UNKNOWN";
    case CMD_REM: return "REM";
    case CMD_RAD: return "RAD";
    case CMD_DEG: return "DEG";
    case CMD_RANDOMIZE: return "RANDOMIZE";
    case CMD_END: return "END";
    case CMD_PRINT: return "PRINT";
    case CMD_INPUT: return "INPUT";
    case CMD_GOTO: return "GOTO";
    case CMD_PREC: return "PREC";
    case CMD_DIM: return "DIM";
    case CMD_IF: return "IF";
    case CMD_FOR: return "FOR";
    case CMD_NEXT: return "NEXT";
    case CMD_WHILE: return "WHILE";
    case CMD_WEND: return "WEND";
    case CMD_GOSUB: return "GOSUB";
    case CMD_RETURN: return "RETURN";
    case CMD_LET: return "LET";
    case CMD_STOP: return "STOP";
    case CMD_ON: return "ON";
    case CMD_DO: return "DO";
    case CMD_LOOP: return "LOOP";
    case CMD_UNTIL: return "UNTIL";
    case CMD_DATA: return "DATA";
    case CMD_READ: return "READ";
    case CMD_RESTORE: return "RESTORE";
    case CMD_DEF: return "DEF";
    default: return "?";
  }
}

static void disassemble() {
  Serial.println("DISASM 1");
  Serial.println("LINE HEX COMMAND OPERAND");
  for (int i = 0; i < listing.count; ++i) {
    const SourceLine& row = listing[i];
    for (unsigned j = 0; j < row.count; ++j) {
      const Instruction& ins = row.code[j];
      char prefix[32];
      std::snprintf(prefix, sizeof(prefix), "%d %02X %s", row.number,
                    unsigned(ins.op), opcodeName(ins.op));
      Serial.print(prefix);
      if (ins.operand.length()) {
        Serial.print(" ");
        Serial.print(ins.operand.c_str());
      }
      Serial.println();
    }
  }
  Serial.println("POSTFIX CACHE");
  for (int i = 0; i < exprCacheCount; ++i) {
    Serial.print(i);
    Serial.print(" INFIX ");
    Serial.println(exprCache[i].infix.c_str());
    Serial.print(i);
    Serial.print(" POSTFIX ");
    Serial.println(exprCache[i].postfix.c_str());
  }
  Serial.println("END DISASM");
}

#ifdef ARDUINO_ARCH_ESP32
#include <Preferences.h>
#endif

static const unsigned long rates[] = {9600,19200,38400,57600,115200,230400,460800,921600};
static unsigned long activeRate = 115200;
static uint32_t switchedAt;
static bool switching;

unsigned long consoleBaud() {
#ifdef ARDUINO_ARCH_ESP32
  Preferences prefs;
  if (prefs.begin("yazeka-uart", true)) {
    unsigned long saved = prefs.getULong("baud", 115200);
    prefs.end();
    for (auto rate : rates) if (saved == rate) activeRate = saved;
  }
#endif
  return activeRate;
}

static void setRate(unsigned long rate) {
#ifdef ARDUINO_ARCH_ESP32
  Serial.flush();
  Serial.updateBaudRate(rate);
#endif
  activeRate = rate;
}

static bool saveRate() {
#ifdef ARDUINO_ARCH_ESP32
  Preferences prefs;
  if (!prefs.begin("yazeka-uart", false)) return false;
  bool ok = prefs.getULong("baud", 0) == activeRate ||
            prefs.putULong("baud", activeRate) == sizeof(activeRate);
  prefs.end();
  return ok;
#else
  return true;
#endif
}

static void baudReply(const char *result, unsigned long rate) {
  Serial.print("\x02YZB ");
  Serial.print(result);
  Serial.print(" ");
  Serial.print(rate);
  Serial.print("\x03");
}

void processInput(String input) {
  const bool previousFailure = runtimeFailed;
  runtimeFailed = false;
#ifdef YAZEKA_AUTH
  if (!authorizeInput(input)) return;
#else
  if (programState == IDLE && !uploading() && input.equalsIgnoreCase("AUTH STATUS")) {
    Serial.println("AUTH OFF");
    return;
  }
#endif
  if (uploading()) {
    transferCommand(input);
    return;
  }
  if (input.length() > MAX_INPUT_LENGTH) {
    Serial.println("Input line too long");
    return;
  }
  if (programState == IDLE && input.startsWith("BAUD ")) {
    for (auto rate : rates) {
      char command[24];
      std::snprintf(command, sizeof(command), "BAUD %lu", rate);
      if (input == command) {
        baudReply("SWITCH", rate);
        setRate(rate);
        switchedAt = millis();
        switching = true;
        return;
      }
    }
    Serial.println("Invalid baud rate");
    return;
  }
  if (input.equalsIgnoreCase("BREAK")) {
    if (programState != IDLE || paused) breakProgram();
    return;
  }
  if (programState == AWAIT_INPUT) {
    if (awaitingInputVarName.endsWith("$")) {
      // The complete reply is data, including whitespace and an empty line.
      setStringValue(awaitingInputVarName, input);
    } else {
      input.trim();
      if (!input.length()) return;
      double value = evalExprFast(input, isRadiansMode);
      setVariableValue(awaitingInputVarName, value);
    }
    awaitingInputVarName = "";
    const Continuation position = pendingInput;
    pendingInput = {};
    if (runtimeFailed) return;
    programState = RUNNING;
    resumeAt(position);
    return;
  }
  if (input.equalsIgnoreCase("DISASM")) {
    runtimeFailed = previousFailure;
    if (programState == IDLE) disassemble();
    else Serial.println("DISASM requires an idle console");
    return;
  }
  if (!input.length() || transferCommand(input)) return;

  // Only unquoted backslashes separate pasted commands. A physical
  // line ending always starts a fresh line, even after a malformed quote.
  bool quoted = false;
  int start = 0;
  for (int i = 0; i <= (int)input.length(); ++i) {
    const char c = input.charAt(i);
    if (c == '"') quoted = !quoted;
    if (i < (int)input.length() && c != '\r' && c != '\n' &&
        (c != '\\' || quoted)) continue;
    String segment = input.substring(start, i);
    if (segment.length() != (size_t)(i - start)) {
      runtimeError("Out of memory");
      return;
    }
    start = i + 1;
    quoted = false;
    segment.trim();
    if (!segment.length()) continue;
    // Refuse a live reset without poisoning the running expression evaluator.
    if (programState == RUNNING && segment.substring(0, 3).equalsIgnoreCase("NEW") &&
        (segment.length() == 3 || segment.charAt(3) == ' ' || segment.charAt(3) == '\'')) {
      Serial.println("Use BREAK before NEW");
      return;
    }
    if (isProgramLineStart(segment)) storeLine(segment, terminalEcho);
    else executeImmediate(segment);
    if (runtimeFailed) return;
  }
}

void pollSerial() {
  if (switching && (uint32_t)(millis() - switchedAt) >= 2000) {
    switching = false;
    setRate(9600);
  }
#ifdef YAZEKA_AUTH
  expireAuthentication();
#endif
  if (uploading()) expireTransfer();
  if (Serial.available() > 0) {
    char c = Serial.read();
    // Ignore line endings and all other traffic until confirmed at the new rate.
    if (switching) {
      if (c == '\x06' || c == '\x07') {
        switching = false;
        baudReply(c == '\x07' && !saveRate() ? "UNSAVED" : "OK", activeRate);
      }
      return;
    }
    // Public ENQ reports only console availability. No echo, line terminator,
    // command dispatch or changes to pending input, CRLF pairing or login.
    if (c == '\x05' || c == 0) {
      const char* state = uploading() || discardReason ? "BUSY" :
                          programState == AWAIT_INPUT ? "INPUT" :
                          programState == RUNNING ? "RUNNING" :
                          inputBuffer.length() ? "BUSY" : "READY";
      if (!c) {
        Serial.print("\x02YZB ");
        Serial.print(activeRate);
        Serial.print(" ");
      } else Serial.print("\x02YZ1 ");
      Serial.print(state);
      Serial.print("\x03");
      return;
    }
    // RUN may reach INPUT between CR and LF. Consume the pair only once.
    static bool previousCR = false;
    bool pairedLF = previousCR && c == '\n';
    previousCR = c == '\r';
    if (pairedLF) return;

    if (discardReason) {
      // Do not execute a prefix or suffix of an oversized command.
      if (c == '\r' || c == '\n') {
        if (terminalEcho) Serial.println();
        Serial.println(discardReason);
        if (uploading()) Serial.println("NACK FRAME");
        discardReason = nullptr;
        if (programState == IDLE) Serial.println("Ready.");
      }
      return;
    }
    if (c == '\r' || c == '\n') {
      if (terminalEcho) Serial.println();

      processInput(inputBuffer);
      inputBuffer = "";
      if (switching) return;

      if (programState == IDLE) {
        Serial.println("Ready.");
      }
    }
    else if (c == '\b' || c == 127) {
      if (inputBuffer.length() > 0) {
        inputBuffer.remove(inputBuffer.length() - 1);
        if (terminalEcho) Serial.print("\b \b");
      }
    }
    else if (isPrintable(c)) {
      if (inputBuffer.length() >= serialLimit + (uploading() && inputBuffer.charAt(0)=='@' ? 10 : 0)) {
        inputBuffer = "";
        discardReason = "Input line too long";
        return;
      }
      if (!inputBuffer.reserve(inputBuffer.length() + 1)) {
        releaseText(inputBuffer);
        discardReason = "Out of memory";
        return;
      }
      inputBuffer += c;
      if (terminalEcho) Serial.print(c);
    }
  }
}
