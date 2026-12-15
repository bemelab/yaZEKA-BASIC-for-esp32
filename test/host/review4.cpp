#include "Arrays.h"
#include "Calculator.h"
#include "Console.h"
#include "Expressions.h"
#include "Program.h"
#include "Variables.h"
#include <cassert>
#include <sstream>

void loop();

static std::ostringstream log4;
static void resetCase() {
  newProgram();
  log4.str("");
}
static void run(std::initializer_list<const char *> lines, const char *expected,
                bool failed = false) {
  resetCase();
  for (auto line : lines)
    storeLine(line);
  startProgram();
  for (int i = 0; i < 500 && programState == RUNNING; ++i)
    loop();
  assert(programState == IDLE && runtimeFailed == failed);
  assert(log4.str() == expected);
  if (!failed)
    assert(forLoopStackPtr == -1 && whileLoopStackPtr == -1 &&
           gosubStackPtr == -1);
}
static void send(const std::string &s) {
  Serial.incoming = s + "\r";
  while (Serial.available())
    loop();
}

static void consoleCases() {
  resetCase();
  send("10 GOTO 10");
  processInput("A(0)=23");
  processInput("B=9");
  send("LET NEW");
  assert(runtimeFailed && programSize == 1);
  send("NEW BAD");
  assert(runtimeFailed && programSize == 1 && getVariableValue("B") == 9);
  processInput("PRINT A(0)");
  assert(!runtimeFailed && getArrayValue("A", 0) == 23);
  startProgram();
  for (auto cmd : {"NEW", "NEW BAD"}) {
    processInput(cmd);
    loop();
    assert(programState == RUNNING && !runtimeFailed && programSize == 1 &&
           getArrayValue("A", 0) == 23);
  }
  processInput(" BREAK ");
  assert(programState == IDLE && findVariable("BREAK") == -1);
  processInput(R"(RUN\BREAK)");
  assert(programState == IDLE && !runtimeFailed);
  processInput("NEW ' clear");
  assert(programSize == 0 && findVariable("B") < 0);
  processInput(R"(10 PRINT 7\A=1\A=1/0\B=8\NEW)");
  assert(runtimeFailed && programSize == 1 && findVariable("B") < 0 &&
         getVariableValue("A") == 1);
  processInput("B=8");
  assert(!runtimeFailed && getVariableValue("B") == 8);
  resetCase();
  storeLine("10 INPUT A$");
  startProgram();
  loop();
  processInput(" BREAK ");
  assert(getStringValue("A$") == " BREAK ");
  for (auto arg : {"", "3ABC", "-1", "16", "2.5", "9999999999999999999"}) {
    processInput("PREC 3");
    processInput(String("PREC ") + arg);
    assert(runtimeFailed && printPrecision == 3);
  }
  run({"10 PREC 5ABC"}, "Invalid precision at line 10\n", true);
  assert(printPrecision == 3);
  processInput("PREC 15");
  assert(printPrecision == 15);
  processInput("PREC 0");
  assert(printPrecision == 0);
  processInput("PREC 6");
  run({"10 PRINT 1;", "20 PRINT", "30 PRINT 2"}, "1.000000\n2.000000\n");
  resetCase();
  processInput("PRINT");
  assert(log4.str() == "\n");
}

static void loopCases() {
  for (auto head : {"20 IF 1 THEN WHILE 1", "20 IF 0 THEN X=1 ELSE WHILE 1"}) {
    run({"10 WHILE 0", head, "30 WEND", "40 X=99", "50 WEND"},
        "Ambiguous loop in skipped IF at line 10\n", true);
    assert(findVariable("X") < 0);
  }
  run({"10 FOR I=2 TO 1", "20 IF 1 THEN FOR J=1 TO 2", "30 NEXT", "40 INPUT X",
       "50 NEXT I"},
      "Ambiguous loop in skipped IF at line 10\n", true);
  run({"10 WHILE 0", "20 IF 1/0 THEN WHILE 1:WEND ELSE PRINT 9",
       "30 WEND:PRINT 7"},
      "7.000000\n");
  run({"10 FOR I=1 TO 40", "20 GOSUB 100", "30 NEXT I", "40 PRINT 7:END",
       "100 WHILE 1", "110 GOSUB 200:RETURN", "120 WEND",
       "200 FOR J=1 TO 2:RETURN"},
      "7.000000\n");
  run({"10 WHILE 1:GOSUB 30", "20 END", "30 WEND"},
      "WEND without WHILE at line 30\n", true);
  run({"10 FOR I=1 TO 2:GOSUB 30", "20 END", "30 NEXT I"},
      "NEXT without matching FOR at line 30\n", true);
  run({"10 GOSUB 30", "20 END", "30 PRINT 7"},
      "7.000000\nGOSUB without RETURN at line 10\n", true);
  run({"10 FOR I=3 TO 4", "20 FOR i=8 TO 9"},
      "FOR counter already active at line 20\n", true);
  assert(getVariableValue("I") == 3);
  run({"10 FOR I=1 TO 2:NEXT I:FOR i=1 TO 2:NEXT i:PRINT I"}, "3.000000\n");
  resetCase();
  storeLine("10 GOSUB 30");
  storeLine("30 END");
  startProgram();
  loop();
  loop();
  assert(programState == IDLE && !runtimeFailed);
}

static void memoryCases() {
  resetCase();
  storeLine("10 PRINT 1");
  storeLine("30 PRINT 3");
  for (auto n : {"10 ", "20 ", "40 "}) {
    failReserveLength = 80;
    processInput(std::string(n) + std::string(80, 'Z'));
    assert(!failReserveLength && runtimeFailed && programSize == 2);
    assert(lineNumbers[0] == 10 && lineNumbers[1] == 30 &&
           programLines[0] == "PRINT 1" && programLines[1] == "PRINT 3");
  }
  processInput("20 PRINT 2");
  assert(!runtimeFailed && programSize == 3);
  failReserveLength = 5;
  send("X=42+1");
  assert(!failReserveLength && findVariable("X") < 0 &&
         log4.str().find("Out of memory") != std::string::npos);
  send("X=9");
  assert(getVariableValue("X") == 9);
  processInput("A$=\"old\"");
  for (auto line : {"A$=SPACE$(60)", "A$=STRING$(60,65)"}) {
    failReserveLength = 60;
    processInput(line);
    assert(runtimeFailed && !failReserveLength &&
           getStringValue("A$") == "old");
  }
  failReserveLength = 3;
  processInput("A$=\"new\"");
  assert(runtimeFailed && !failReserveLength && getStringValue("A$") == "old");
  processInput("A$=SPACE$(60)");
  assert(!runtimeFailed && getStringValue("A$").size() == 60);
  resetCase();
  for (auto name : {"SIN=7", "millis=8", "DIM ABS(3)", "AND=2"}) {
    processInput(name);
    assert(runtimeFailed);
  }
  run({"10 INPUT sin"}, "Reserved numeric name at line 10\n", true);
  run({"10 FOR cos=1 TO 2"}, "Reserved numeric name at line 10\n", true);
  run({"10 SIN$=\"ok\":PRINT SIN$"}, "ok\n");
  processInput("DIM A(2)");
  processInput("A(0)=7");
  processInput("A(2)=9");
  for (auto bad : {"-0.5", "-0.4", "0.5", "1.5", "2.1"}) {
    processInput(String("A(") + bad + ")=88");
    assert(runtimeFailed);
    processInput(String("PRINT A(") + bad + ")");
    assert(runtimeFailed);
    processInput(String("DIM A(") + bad + ")");
    assert(runtimeFailed);
    assert(getArrayValue("A", 0) == 7 && getArrayValue("A", 2) == 9);
  }
}

static void gridCases() {
  for (int n = 0; n <= MAX_EXPR_CACHE; ++n) {
    for (auto expr : {"PRINT 1/0+GHOST", "PRINT 1/0+NOSUCH(1)"}) {
      resetCase();
      for (int i = 0; i < n; ++i)
        evalExprFast(std::to_string(10000 + i), true);
      assert(exprCacheCount == n);
      processInput(expr);
      assert(runtimeFailed && log4.str() == "Division by zero\n" &&
             findVariable("GHOST") < 0);
      processInput("A=4");
      processInput("B=A*3+5");
      processInput("A=7");
      processInput("B=A*3+5");
      assert(!runtimeFailed && getVariableValue("B") == 26);
    }
  }
  resetCase();
  for (int i = 0; i < 99; ++i)
    setVariableValue("V" + std::to_string(i), 1);
  processInput("PRINT 1/0+GHOST");
  processInput("REAL=7");
  assert(!runtimeFailed && getVariableValue("REAL") == 7);
  for (int a = -10; a <= 10; ++a)
    for (int b = -10; b <= 10; ++b)
      for (int d : {-3, -2, -1, 1, 2, 3}) {
        resetCase();
        storeLine("10 FOR I=" + std::to_string(a) + "/10 TO " +
                  std::to_string(b) + "/10 STEP " + std::to_string(d) + "/10");
        storeLine("20 N=N+1");
        storeLine("30 NEXT I");
        startProgram();
        for (int i = 0; i < 100 && programState == RUNNING; ++i)
          loop();
        assert(!runtimeFailed && programState == IDLE && forLoopStackPtr == -1);
        assert(getVariableValue("N") ==
               ((b - a) * d < 0 ? 0 : (b - a) / d + 1));
      }
}
void review4Checks() {
  auto prev = std::cout.rdbuf(log4.rdbuf());
  consoleCases();
  loopCases();
  memoryCases();
  gridCases();
  std::cout.rdbuf(prev);
  std::cout << "Review 4 passed including allocation failures, 101 cache fills "
               "and 2646 FOR cases.\n";
}
