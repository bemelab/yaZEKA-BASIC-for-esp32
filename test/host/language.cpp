#include "Language.h"
#include "Console.h"
#include "Expressions.h"
#include "PostfixToken.h"
#include "Calculator.h"
#include "Variables.h"
#include "Execution.h"
#include <cassert>
#include <sstream>
#include <fstream>

static void finish() {
  for (int n = 0; programState == RUNNING && n < 500; ++n) executeNextBasicLine();
  assert(programState == IDLE);
}

static void runListing() {
  startProgram();
  finish();
}

void languageChecks() {
  newProgram();
  static_assert(!isPostfixBank(0xEF) && isPostfixBank(0xF0) && isPostfixBank(0xFF));
  PostfixToken token{2, {-1}};
  assert(token.varIndex == -1);
  token.type = 0xFF;
  token.subOpcode = 255;
  assert(isPostfixBank(token.type) && token.subOpcode == 255);
  assert(evalExprFast("2+3*4", true) == 14);
  newProgram();
  {
    storeLine("10 LET A=2+3*4:PRINT A");
    storeLine("20 IF A THEN 40 ELSE 30");
    storeLine("30 END");
    storeLine("40 END");
    std::ostringstream capture;
    auto saved = std::cout.rdbuf(capture.rdbuf());
    const int before = exprCacheCount;
    const int savedPc = pc;
    processInput("disasm");
    std::cout.rdbuf(saved);
    const auto text = capture.str();
    assert(text.find("10 12 LET A=2+3*4") != std::string::npos);
    assert(text.find("10 06 PRINT A") != std::string::npos);
    assert(text.find("20 0B IF A") != std::string::npos);
    assert(text.find("20 08 GOTO 40") != std::string::npos);
    assert(text.find("20 08 GOTO 30") != std::string::npos);
    assert(exprCacheCount == before && programSize == 4 && pc == savedPc && programState == IDLE);
    assert(findVariable("A") < 0);
    assert(evalExprFast("2+3*4", true) == 14);
    const int cached = exprCacheCount;
    assert(cached > 0);
    capture.str("");
    saved = std::cout.rdbuf(capture.rdbuf());
    processInput("DISASM");
    std::cout.rdbuf(saved);
    assert(capture.str().find("POSTFIX CACHE") != std::string::npos);
    assert(capture.str().find(exprCache[0].postfix.c_str()) != std::string::npos);
    assert(exprCacheCount == cached && findVariable("A") < 0);
    storeLine("50 X=1:STOP:X=2");
    storeLine("60 END");
    processInput("DELETE 10-40");
    runListing();
    assert(paused);
    const int suspended = pc;
    processInput("DISASM");
    assert(paused && pc == suspended);
    processInput("CONT");
    finish();
    assert(!paused && getVariableValue("X") == 2);
    newProgram();
  }
  {
    auto probe = [](const char* state) {
      std::ostringstream out;
      auto saved = std::cout.rdbuf(out.rdbuf());
      Serial.incoming = "\x05";
      pollSerial();
      std::cout.rdbuf(saved);
      assert(out.str() == std::string("\x02YZ1 ") + state + "\x03");
    };
    auto wire = [](const char *bytes) {
      std::ostringstream out;
      auto saved = std::cout.rdbuf(out.rdbuf());
      do {
        Serial.incoming = std::string(1, *bytes);
        pollSerial();
      } while (*bytes && *++bytes);
      std::cout.rdbuf(saved);
      return out.str();
    };
    assert(wire("") == "\x02YZB 115200 READY\x03");
    assert(wire("BAUD 9600\r").find("\x02YZB SWITCH 9600\x03") != std::string::npos);
    assert(wire("\x06") == "\x02YZB OK 9600\x03");
    assert(wire("BAUD 921600\r").find("SWITCH") != std::string::npos);
    testTimeOffset += 2100;
    assert(wire("") == "\x02YZB 9600 READY\x03");
    assert(wire("BAUD 123\r").find("Invalid baud") != std::string::npos);
    probe("READY");
    storeLine("10 INPUT \"N=\";N");
    storeLine("20 END");
    startProgram();
    probe("RUNNING");
    executeNextBasicLine();
    assert(programState == AWAIT_INPUT);
    probe("INPUT");
    assert(wire("") == "\x02YZB 9600 INPUT\x03");
    Serial.incoming = "4";
    pollSerial();
    probe("INPUT");
    Serial.incoming = "2\r";
    while (Serial.available()) pollSerial();
    finish();
    probe("READY");
    assert(getVariableValue("N") == 42);
    Serial.incoming = "5";
    pollSerial();
    probe("BUSY");
    Serial.incoming = "0 END\r";
    while (Serial.available()) pollSerial();
    assert(programSize == 3 && lineNumbers[2] == 50);
    probe("READY");
    newProgram();
  }
  // All offsets include the possible one-past-end position at byte 512.
  Instruction boundary{};
  boundary.start = 511;
  boundary.end = boundary.argument = boundary.limit = MAX_INPUT_LENGTH;
  boundary.thenAt = MAX_PROGRAM_LINES;
  boundary.elseAt = 511;
  boundary.branch = true;
  assert(boundary.start == 511 && boundary.argument == 512 && boundary.end == 512);
  assert(boundary.limit == 512 && boundary.thenAt == 1000 && boundary.elseAt == 511 && boundary.branch);
  assert(offsetof(Instruction, op) <= 8);
  extern int stringReadsByValue;
  setStringValue("V$", String(std::string(250, 'A')));
  const int copies = stringReadsByValue;
  assert(evalExprFast("LEN(V$)+ASC(V$)", true) == 315);
  setStringValue("V$", "");
  assert(evalExprFast("LEN(V$)+ASC(V$)", true) == 0);
  assert(stringReadsByValue == copies);
  newProgram();
  extern int stringTermScans;
  setStringValue("A$", "AB");
  const int terms = stringTermScans;
  assert(evalExprFast("LEN(A$)+ASC(A$)+VAL(\"12\")", true)==79);
  setStringValue("A$", "XYZ");
  assert(evalExprFast("LEN(A$)+ASC(A$)+VAL(\"12\")", true)==103);
  assert(stringTermScans == terms);
  newProgram();
  extern int argumentScans;
  defineFunction("FNC(X)=X+1");
  setStringValue("S$", "a,b");
  const String mixed = "FNC(2)+INSTR(1,S$,\",\")+LEN(S$)+VAL(\"12\")+ASC(\"A\")";
  assert(evalExprFast(mixed, true)==85);
  const int scans = argumentScans;
  setStringValue("S$", "abcd,b");
  assert(evalExprFast(mixed, true)==91);
  assert(argumentScans == scans);
  newProgram();
  extern int compiledCallRuns;
  const int beforeCalls = compiledCallRuns;
  setStringValue("S$", "a b");
  assert(evalExprFast("2+LEN(S$)*3", true) == 11);
  assert(exprCacheCount == 1);
  setStringValue("S$", "abcde");
  assert(evalExprFast("2+LEN(S$)*3", true) == 17);
  assert(exprCacheCount == 1);
  assert(compiledCallRuns == beforeCalls + 2);
  assert(evalExprFast("LEN(\") (\")+VAL(\"12\")+ASC(\"A\")", true) == 80);
  assert(evalExprFast("INSTR(\"hello world\",\"world\")", true) == 7);
  for (int i = 1; i <= 130; ++i) {
    String expr = String("LEN(LEFT$(S$,2))+") + String(i);
    assert(evalExprFast(expr, true) == i + 2);
  }
  assert(evalExprFast("2+LEN(S$)*3", true) == 17);
  String longExpr("LEN(S$)");
  for (int i = 0; i < 40; ++i) longExpr += "+1";
  assert(evalExprFast(longExpr, true) == 45);
  setStringValue("S$", "a");
  assert(evalExprFast(longExpr, true) == 41);


  newProgram();
  storeLine("10 X=99:DEF FNSQ(X)=X*X");
  storeLine("20 READ A,B$:RESTORE 80:READ C");
  storeLine("30 DO:A=A+1:LOOP UNTIL A=4");
  storeLine("40 ON C GOSUB 70,90:STOP:Y=FNSQ(A)+1");
  storeLine("50 IF Y=26 THEN 100 ELSE 70");
  storeLine("70 END");
  storeLine("75 DATA 2,\"A,B\"");
  storeLine("80 DATA 2");
  storeLine("90 A=A+1:RETURN");
  storeLine("100 Z=FRE():DONE=1 ' GOTO 70");
  processInput("SAVE \"demo\"");
  assert(!runtimeFailed);
  processInput("RENUM 100,5");
  assert(!runtimeFailed && programLines[1] == "READ A,B$:RESTORE 135:READ C");
  assert(programLines[3] == "ON C GOSUB 125,140:STOP:Y=FNSQ(A)+1");
  assert(programLines[4] == "IF Y=26 THEN 145 ELSE 125");
  assert(programLines[9].endsWith("GOTO 70"));
  runListing();
  assert(paused && !runtimeFailed && getVariableValue("A")==5 && getStringValue("B$")=="A,B");
  processInput("CONT");
  finish();
  assert(!runtimeFailed && !paused && getVariableValue("DONE")==1 && getVariableValue("X")==99);
  std::ostringstream output;
  auto old = std::cout.rdbuf(output.rdbuf());
  processInput("LIST 125-130");
  processInput("VARS");
  std::cout.rdbuf(old);
  assert(output.str().find("125 END")!=std::string::npos && output.str().find("135 DATA")==std::string::npos);
  assert(output.str().find("B$ = A,B")!=std::string::npos);
  processInput("CLEAR");
  assert(findVariable("A")<0 && programSize==10);
  processInput("DELETE 125-");
  assert(programSize==5);
  processInput("RENUM");
  assert(runtimeFailed && lineNumbers[0]==100);
  processInput("LOAD missing");
  assert(runtimeFailed && programSize==5);
  processInput("LOAD DEMO");
  assert(!runtimeFailed && programSize==10 && lineNumbers[0]==10);
  runListing();
  assert(paused);
  processInput("70 END");
  processInput("CONT");
  assert(runtimeFailed && !paused);
  newProgram();
  storeLine("10 A=0:DO:A=A+1:UNTIL A=3:ON 1 GOTO 30");
  storeLine("20 END");
  storeLine("30 ON 0 GOTO 20:A=A+1");
  runListing();
  assert(!runtimeFailed && getVariableValue("A")==4);
  newProgram();
  storeLine("10 A=0:DO WHILE A<3:A=A+1:LOOP");
  storeLine("20 DO UNTIL A=3:DO:A=99:LOOP:LOOP:B=A");
  runListing();
  assert(!runtimeFailed && getVariableValue("B")==3);
  newProgram();
  storeLine("10 IF 1 THEN STOP:A=8 ELSE A=99");
  runListing();
  assert(paused);
  processInput("CONT");
  finish();
  assert(!runtimeFailed && getVariableValue("A")==8);
  processInput("SAVE");
  processInput("10 END");
  failReserveLength = 28;
  processInput("LOAD");
  assert(runtimeFailed && programLines[0]=="END" && getVariableValue("A")==8);
  failReserveLength = 0;
  processInput("LOAD");
  assert(!runtimeFailed && findVariable("A")<0);
  for (auto bad : {"Y=FRE(1)","READ V","DATA 1:READ V$","ON 1.5 GOTO 10","LOOP","DO",
                   "DEF FNX(A)=FNX(A):Y=FNX(1)","DO:GOSUB 20:END"}) {
    newProgram();
    storeLine(String("10 ")+bad);
    if (programLines[0].indexOf("GOSUB")>=0) storeLine("20 LOOP");
    runListing();
    assert(runtimeFailed);
  }
  newProgram();
  for (int i=1;i<=32;++i) storeLine(String(i)+" DO");
  for (int i=34;i<=65;++i) storeLine(String(i)+" LOOP UNTIL 1");
  runListing();
  assert(!runtimeFailed && doTop==-1);
  storeLine("33 DO");
  runListing();
  assert(runtimeFailed);
  newProgram();
  std::ifstream sample("test progs/programs/language120.bas");
  assert(sample);
  std::string line;
  while (std::getline(sample,line)) storeLine(line);
  processInput("RENUM 100,10");
  assert(!runtimeFailed);
  output.str("");
  old = std::cout.rdbuf(output.rdbuf());
  runListing();
  assert(paused && getVariableValue("S")==14);
  processInput("CONT");
  finish();
  std::cout.rdbuf(old);
  assert(!runtimeFailed && getVariableValue("N")==3);
  assert(output.str().find("Sum of squares")!=std::string::npos);
  assert(output.str().find("Stopped\n3")!=std::string::npos);
  newProgram();
  storeLine("10 X=42:DEF FNADD(X)=X+1:Y=2*FNADD(FNADD(3))");
  runListing();
  assert(!runtimeFailed && getVariableValue("X")==42 && getVariableValue("Y")==10);
  newProgram();
  // An edit removes DEF FN bindings. The same spelling resolves to an array again.
  storeLine("10 DIM FNQ(2):FNQ(1)=73");
  storeLine("20 DEF FNQ(X)=X+1:Y=FNQ(1)");
  runListing();
  assert(!runtimeFailed && getVariableValue("Y")==2);
  storeLine("30 END");
  processInput("Z=FNQ(1)");
  assert(!runtimeFailed && getVariableValue("Z")==73);
  defineFunction("FNQ(X)=X+9");
  assert(!runtimeFailed);
  processInput("Z=FNQ(1)");
  assert(!runtimeFailed && getVariableValue("Z")==10);
  breakProgram();
  processInput("Z=FNQ(1)");
  assert(!runtimeFailed && getVariableValue("Z")==73);
  // Ordinary breaks must preserve the warm numeric cache.
  const int warmCount = exprCacheCount;
  breakProgram();
  assert(warmCount > 0 && exprCacheCount == warmCount);
  newProgram();
  // Force slot 50 to collide with the live compiled caller in slot 0.
  defineFunction("FNB(X)=X");
  String body("FNA(Y)=FNB(1)");
  for (int i = 2; i <= 51; ++i) body += String("+FNB(") + String(i) + ")";
  defineFunction(body);
  const int calls = compiledCallRuns;
  for (int pass = 1; pass <= 2; ++pass) {
    assert(evalExprFast("FNA(1)+9", true) == 1335);
    assert(!runtimeFailed && exprCacheCount == 50);
    assert(compiledCallRuns == calls + pass);
  }
  assert(evalExprFast("12345", true) == 12345 && exprCacheCount == 51);
  newProgram();
  // Fail a nested allocation after binding X. An identical retry must work.
  processInput("X=42");
  processInput("R=19");
  defineFunction("FNL(X)=LEN(SPACE$(X))+1");
  std::ostringstream failure;
  auto previousOutput = std::cout.rdbuf(failure.rdbuf());
  failReserveLength = 173;
  processInput("R=FNL(173)+1");
  std::cout.rdbuf(previousOutput);
  assert(!failReserveLength && runtimeFailed);
  assert(failure.str().find("Out of memory") != std::string::npos);
  assert(getVariableValue("X")==42 && getVariableValue("R")==19);
  processInput("R=FNL(173)+1");
  assert(!runtimeFailed && getVariableValue("R")==175 && getVariableValue("X")==42);
  newProgram();
  storeLine("10 GOTO 30");
  storeLine("20 END");
  storeLine("30 GOSUB 20");
  processInput("RENUM 2147483647,1");
  assert(runtimeFailed && lineNumbers[0]==10);
  processInput("RENUM 1,1");
  assert(!runtimeFailed && programLines[0]=="GOTO 3" && programLines[2]=="GOSUB 2");
  processInput("SAVE ../invalid");
  assert(runtimeFailed);
  newProgram();
  for (int i=1; i<=800; ++i) storeLine(String(i)+" REM test");
  processInput("SAVE");
  assert(runtimeFailed && programSize==800);
  processInput("LOAD");
  assert(!runtimeFailed && programSize==1);
  newProgram();
  // The editor text may be unavailable after compilation. Exercise jumps,
  // repeated assignments, loop skipping, DATA and string operands without it.
  for (auto row : {"10 DATA 2,\"VM\"", "20 READ N,S$", "30 A=0",
                   "40 FOR I=1 TO N", "50 A=A+I", "60 NEXT I",
                   "70 FOR J=1 TO 0", "80 A=99", "90 NEXT J",
                   "100 IF A=3 THEN GOSUB 130 ELSE A=0", "110 END",
                   "130 A=A+LEN(S$)", "140 RETURN"}) storeLine(row);
  for (int i=0; i<programSize; ++i) releaseText(const_cast<String&>(programLines[i]));
  runListing();
  assert(!runtimeFailed && getVariableValue("A")==5 && getStringValue("S$")=="VM");
  newProgram();
  std::cout << "Language checks passed.\n";
}
