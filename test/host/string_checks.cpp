#include "Variables.h"
#include "Console.h"
#include "Program.h"
#include "Expressions.h"
#include "StringFunctions.h"
#include <cassert>

void loop();

static std::string capture(const String& input, bool serial = false) {
  std::ostringstream output;
  auto previous = std::cout.rdbuf(output.rdbuf());
  if (serial) {
    Serial.incoming = input;
    while (Serial.available()) pollSerial();
  } else {
    processInput(input);
    for (int i = 0; i < 20 && programState == RUNNING; ++i) loop();
  }
  std::cout.rdbuf(previous);
  return output.str();
}

void stringChecks() {
  newProgram();
  assert(capture("LEN(\"A=B\")") == "3.000000\n");
  assert(capture("INSTR(\"A=B\",\"=\")") == "2.000000\n");
  assert(capture("A(1=1)=42") == "A(1) = 42.000000\n");
  assert(capture("A(1=1)") == "42.000000\n");
  assert(capture("A(LEN(\"=\"))=7") == "A(1) = 7.000000\n");
  storeLine("10 A(LEN(\"=\"))=9");
  storeLine("20 PRINT A(1)");
  assert(capture("RUN") == "9.000000\n");
  newProgram();
  assert(capture("PRINT 1/0+LEN(GHOST$)") == "Division by zero\n");
  assert(runtimeFailed && findVariable("GHOST$") < 0);
  assert(capture("PRINT 1/0+LEN(SPACE$(256))") == "Division by zero\n");
  assert(capture("PRINT LEN(SPACE$(256))+1/0") == "String too long\n");
  assert(capture("PRINT 1/0+INSTR(A$,B$)") == "Division by zero\n");
  assert(findVariable("A$") < 0 && findVariable("B$") < 0);
  assert(capture("PRINT 3+4*LEN(SPACE$(1+LEN(\"A )\")))") == "19.000000\n");
  assert(capture("PRINT 3+VAL(\"1.25\")+ASC(\"Z\")") == "94.250000\n");
  assert(capture("PRINT 1+INSTR(\"A )B\",\"B\")") == "5.000000\n");
  assert(capture("PRINT 2+3") == "5.000000\n");
  newProgram();
  const std::string full = "X=7" + std::string(MAX_INPUT_LENGTH - 3, ' ');
  capture(full + "\r", true);
  assert(getVariableValue("X") == 7);
  auto output = capture("X=9" + std::string(MAX_INPUT_LENGTH - 3, ' ') + "1\r\nY=8\n", true);
  assert(output.find("Input line too long") != std::string::npos);
  assert(getVariableValue("X") == 7 && getVariableValue("Y") == 8);
  capture("A$=STRING$(255,65)");
  assert(getStringValue("A$") == std::string(255, 'A'));
  for (auto cmd : {"A$=SPACE$(256)", "A$=STRING$(1000000,65)", "A$=A$+\"Z\""}) {
    assert(capture(cmd).find("String too long") != std::string::npos);
    assert(getStringValue("A$") == std::string(255, 'A'));
  }
  capture("A$=\"" + std::string(256, 'X') + "\"");
  assert(runtimeFailed && getStringValue("A$").length() == 255);
  capture("A$=\"AB\"");
  assert(capture("PRINT LEFT$(\"A,B\",2)") == "A,\n");
  assert(capture("PRINT MID$(UPPER$(\"a,)b\"),2,2)") == ",)\n");
  assert(capture("PRINT RIGHT$(\"X\"+LEFT$(\"AB,C\",3),2)") == "B,\n");
  assert(capture("PRINT STRING$(3,\"+\");\";\";CHR$(65)") == "+++;A\n");
  assert(capture("PRINT STR$(LEN(A$)+1)") == "3\n");
  assert(capture("PRINT LEN(A$)+1") == "3.000000\n");
  assert(capture("PRINT 1+LEN(A$)") == "3.000000\n");
  capture("A$=\"ABCDE\"");
  assert(capture("PRINT LEN(A$)+1") == "6.000000\n");
  assert(capture("PRINT LEN(\")\")+ASC(\"A\")") == "66.000000\n");
  assert(capture("PRINT VAL(\"-2.5\")*2+INSTR(2,\"ABA\",\"A\")") == "-2.000000\n");
  assert(capture("PRINT MAX(1,LEN(MID$(A$,2,3)))") == "3.000000\n");
  assert(capture("PRINT MID$(A$,LEN(\"A,B\"),2)") == "CD\n");
  for (auto cmd : {"A$=MID$(\"a\",,2)", "A$=LEFT$(\"a\",2", "A$=UPPER$(\"x\",1)"}) {
    capture(cmd);
    assert(runtimeFailed && getStringValue("A$") == "ABCDE");
  }
  String nested = "\"x\"";
  for (int i = 1; i < MAX_STRING_DEPTH; ++i) nested = "UPPER$(" + nested + ")";
  assert(capture("PRINT " + nested) == "X\n");
  capture("A$=UPPER$(" + nested + ")");
  assert(runtimeFailed && getStringValue("A$") == "ABCDE");
  assert(capture("PRINT LEN(A$)") == "5.000000\n");
  newProgram();
  storeLine("10 A$=\"abc\"");
  storeLine("20 PRINT LEN(A$)+1");
  storeLine("30 A$=\"XY\":PRINT LEN(A$)+1");
  storeLine("40 IF 1 THEN PRINT LEFT$(A$,1);LEN(A$)");
  assert(capture("RUN") == "4.000000\n3.000000\nX2.000000\n");
  newProgram();
  for (int i = 0; i < 100; ++i) evalExprFast(std::to_string(i), true);
  capture("A$=\"ab\"");
  assert(capture("PRINT LEN(A$)+VAL(\"5\")") == "7.000000\n");
  capture("A$=\"a\"");
  assert(capture("PRINT LEN(A$)+VAL(\"5\")") == "6.000000\n");
  std::cout << "Serial, string and mixed expression checks passed.\n";
}
