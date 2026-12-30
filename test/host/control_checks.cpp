#include "Calculator.h"
#include "Precompile.h"
#include "Expressions.h"
#include "Console.h"
#include "Program.h"
#include "Variables.h"
#include <cassert>
#include <sstream>

void loop();

static std::string runCase(std::initializer_list<const char*> lines) {
  newProgram();
  for (auto line : lines) storeLine(line);
  std::ostringstream log;
  auto previous = std::cout.rdbuf(log.rdbuf());
  startProgram();
  for (int i = 0; i < 60 && programState == RUNNING; ++i) loop();
  std::cout.rdbuf(previous);
  return log.str();
}

void controlChecks() {
  // A cached variable subscript must follow both the index and array storage.
  assert(runCase({"10 DIM R(1)", "20 FOR J=0 TO 3", "30 R(j)=J+4",
                  "40 X=R(J)", "50 NEXT J", "60 PRINT X:R(0)=1:PRINT R(2)"})
         == "7.000000\n6.000000\n");
  assert(runCase({"10 DIM R(2):J=1", "20 FOR I=1 TO 2", "30 X=R(J)",
                  "40 DIM R(1,1)", "50 NEXT I"})
         == "Invalid array index or rank at line 30\n");
  assert(runCase({"10 DIM R(2):J=1", "20 FOR I=1 TO 2", "30 R(J)=I",
                  "40 J=0.5", "50 NEXT I"})
         == "Invalid array index at line 30\n");
  assert(runCase({"10 DIM R(2)", "20 FOR J=0 TO 1", "30 R(J+1)=J+8",
                  "40 X=R(J+1)", "50 NEXT J", "60 PRINT X"}) == "9.000000\n");

  assert(runCase({"10 DIM R(1):R(1)=9:J=1:M=2:C=3",
                  "20 FOR I=1 TO 4", "30 X=R(J)*M+C", "40 Y=X-C*M",
                  "50 Z=INT(Y/M)", "60 R(J)=Z", "70 NEXT I",
                  "80 PRINT X:Y=INT(-7/2):PRINT Y"}) == "9.000000\n-3.000000\n");
  assert(runCase({"10 X=7:B=2", "20 FOR I=1 TO 2", "30 Y=INT(X/B)",
                  "40 B=0", "50 NEXT I"}) == "Division by zero at line 30\n");
  assert(getVariableValue("Y")==3);
  assert(runCase({"10 I=2:X=4", "20 FOR J=1 TO 2", "30 X=X*I+1",
                  "40 I=10^308", "50 NEXT J"}) == "Math domain or range error at line 30\n");
  assert(getVariableValue("X")==9);
  assert(runCase({"10 FOR I=1 TO 2", "20 NEXT i", "30 FOR J=1 TO 2",
                  "40 GOTO 20"}) == "NEXT without matching FOR at line 20\n");
  newProgram();
  // Compiling a listing must not run a branch, create variables or report
  // expression errors before their line executes.
  assert(runCase({"10 GOTO 40", "20 A=1/0+GHOST", "30 B=(1+",
                  "40 X=3:PRINT X"})=="3.000000\n");
  assert(findVariable("GHOST")<0 && findVariable("A")<0);
  newProgram();
  storeLine("10 A=2");
  storeLine("20 B=A*4+3");
  assert(findVariable("A")<0 && findVariable("B")<0);
  String compiled;
  assert(precompiledPostfix("A*4+3",compiled) && compiled=="VAR_A 4 * 3 +");
  const uint8_t* code = nullptr;
  assert(precompiledPostfix("A*4+3",compiled,&code) && code);
  assert(code[0]==5 && code[1]==2 && code[2]==4 && code[3]==5);
  assert(code[4]==1 && code[13]==7 && code[14]==1 && code[23]==5);
  uint8_t small[4] = {0,0,0,99};
  assert(!encodeNumericPostfix(compiled,small,3) && small[3]==99);
  assert(!precompiledPostfix("A*4-3",compiled,&code) && !code);
  for (int repeat=0; repeat<2; ++repeat) {
    clearRuntime();
    if (repeat) setVariableValue("OTHER", 99);
    String::literalReads = 0;
    startProgram();
    for (int i=0;i<5 && programState==RUNNING;++i) loop();
    assert(!runtimeFailed && getVariableValue("B")==11);
    assert(String::literalReads == 0);
  }
  storeLine("20 B=A*4-3");
  startProgram();
  for (int i=0;i<5 && programState==RUNNING;++i) loop();
  assert(!runtimeFailed && getVariableValue("B")==5);
  newProgram();
  assert(!precompiledPostfix("A*4+3",compiled));
  bool dynamic = false;
  assert(calculator.toPostfix("LEN(A$)", &dynamic) == "@LEN(A$)" && dynamic);
  assert(runCase({"10 PRINT LEN(\"AB\")", "20 PRINT ASC(\"A\")",
                  "30 PRINT INSTR(\"AB\",\"B\")"}) == "2.000000\n65.000000\n2.000000\n");
  extern int cacheProbes;
  newProgram();
  for (auto line : {"10 DIM B(1)", "20 FOR I=1 TO 5", "30 B(1)=I",
                    "40 A=B(1)", "50 IF A>0 THEN X=A+1", "60 NEXT"}) storeLine(line);
  startProgram();
  for (int i = 0; i < 10; ++i) loop();
  cacheProbes = 0;
  for (int i = 0; i < 4; ++i) loop();
  assert(getVariableValue("X") == 4 && !runtimeFailed);
  assert(cacheProbes <= 5);
  // Recycle every slot while the prepared lines are still active.
  for (int i = 0; i < 120; ++i) evalExprFast(std::to_string(7000+i),true);
  for (int i = 0; i < 12 && programState == RUNNING; ++i) loop();
  assert(!runtimeFailed && getVariableValue("X") == 6 && programState == IDLE);
  newProgram();
  for (auto line : {"10 FOR K=1 TO 3", "20 GOSUB 60", "30 NEXT K", "40 END",
                    "60 RETURN"}) storeLine(line);
  startProgram();
  for (int i = 0; i < 4; ++i) loop();
  String::substringCalls = 0;
  loop();
  loop();
  assert(pc == 2 && gosubStackPtr == -1 && String::substringCalls == 0);
  for (int i = 0; i < 8 && programState == RUNNING; ++i) loop();
  assert(programState == IDLE && !runtimeFailed);
  storeLine("60");
  startProgram();
  loop();
  loop();
  assert(runtimeFailed && gosubStackPtr == -1);
  newProgram();
  for (auto line : {"10 A=0", "20 FOR I=1 TO 3", "30 A=A+1", "40 NEXT I"})
    storeLine(line);
  startProgram();
  for (int i = 0; i < 4; ++i) loop();
  String::substringCalls = 0;
  loop();
  String::uppercaseCalls = 0;
  loop();
  assert(String::uppercaseCalls == 0);
  assert(getVariableValue("A") == 2 && pc == 2);
  assert(String::substringCalls == 0);
  for (int i = 0; i < 12 && programState == RUNNING; ++i) loop();
  assert(getVariableValue("A") == 3);
  storeLine("30 A=A+2");
  startProgram();
  for (int i = 0; i < 12 && programState == RUNNING; ++i) loop();
  assert(programState == IDLE && getVariableValue("A") == 6);
  newProgram();
  for (auto line : {"10 DIM B(3)", "20 A=0", "30 FOR K=1 TO 3",
                    "40 B(K)=K", "50 IF K<3 THEN A=A+B(K)", "60 NEXT"})
    storeLine(line);
  startProgram();
  for (int i = 0; i < 6; ++i) loop();
  String::substringCalls = 0;
  for (int i = 0; i < 6; ++i) loop();
  assert(!runtimeFailed && getVariableValue("A") == 3);
  assert(String::substringCalls == 0);
  assert(runCase({"10 FOR I=1 TO 3", "20 IF I=1 THEN X=3 ELSE X=4",
                  "30 NEXT I", "40 PRINT X"}) == "4.000000\n");
  assert(runCase({"10 FOR I=1 TO 2", "20 B(2-I)=I", "30 NEXT",
                  "40 PRINT B(0)"}) == "2.000000\n");
  runCase({"10 FOR I=1 TO 2", "20 B(1-I)=I", "30 NEXT"});
  assert(runtimeFailed && programState == IDLE);

  assert(runCase({"10 FOR I=1 TO 5", "20 IF I=2 THEN I=3.5", "30 PRINT I",
                  "40 NEXT I"}) == "1.000000\n3.500000\n4.500000\n");
  assert(runCase({"10 FOR I=5 TO 1 STEP -2", "20 PRINT I", "30 NEXT"}) ==
         "5.000000\n3.000000\n1.000000\n");
  for (auto next : {"30 NEXT I", "30 NEXT I:REM"}) {
    auto up = runCase({"10 FOR I=0 TO 0.3 STEP 0.1", "20 PRINT I", next});
    assert(up == "0.000000\n0.100000\n0.200000\n0.300000\n");
    assert(!runtimeFailed && programState == IDLE && forLoopStackPtr == -1);
    auto down = runCase({"10 FOR I=0.3 TO 0 STEP -0.1", "20 PRINT I", next});
    assert(down == "0.300000\n0.200000\n0.100000\n0.000000\n");
    assert(!runtimeFailed && programState == IDLE && forLoopStackPtr == -1);
    for (auto start : {"10 FOR I=0 TO 0.000025 STEP 0.00001",
                       "10 FOR I=0 TO -0.000025 STEP -0.00001"}) {
      assert(runCase({start, "20 PRINT 1", next}) == "1.000000\n1.000000\n1.000000\n");
      assert(!runtimeFailed && programState == IDLE && forLoopStackPtr == -1);
    }
  }
  runCase({"10 FOR I=1 TO 2 STEP 0.00000000000000001", "20 NEXT I"});
  assert(runtimeFailed && programState == IDLE);

  for (auto line : {"20 FOR I=1 TO 1 STEP 0", "20 FOR I=2 TO 4 STEP 3-3",
                    "20 FOR I=1/0 TO 2", "20 FOR I=1 TO 1/0",
                    "20 FOR I=1 TO 2 STEP 1/0", "20 WHILE 1/0"}) {
    auto log = runCase({"10 I=7", line, "30 X=1", "40 NEXT I"});
    assert(programState == IDLE && runtimeFailed && log.find("at line 20") != std::string::npos);
    assert(forLoopStackPtr == -1 && whileLoopStackPtr == -1);
    assert(getVariableValue("I") == 7 && findVariable("X") < 0);
    processInput("X=9");
    assert(!runtimeFailed && getVariableValue("X") == 9);
  }
  runCase({"10 FOR J=1 TO 3", "20 FOR I=1 TO 2 STEP 0"});
  assert(runtimeFailed && forLoopStackPtr == 0 && forLoopStack[0].varName == "J");
  runCase({"10 WHILE 1", "20 WHILE 1/0"});
  assert(runtimeFailed && whileLoopStackPtr == 0);
  auto text = runCase({"10 REM ignored:PRINT 42", "20 X=1:rEm: X=99",
                       "30 IF 1 THEN REM ignored:PRINT 8", "40 PRINT \"REM:OK\"",
                       "50 REMARK=3", "60 PRINT X+REMARK"});
  assert(!runtimeFailed && text == "REM:OK\n4.000000\n");
  for (auto line : {"10 GOTO 999", "10 GOSUB 999", "10 IF 1 THEN 999",
                    "10 IF 0 THEN 20 ELSE 999", "10 GOTO 30ABC", "10 GOSUB 30.1",
                    "10 IF 1 THEN 30ABC", "10 GOSUB", "10 GOTO 0",
                    "10 GOTO 4294967326", "10 GOSUB -30"}) {
    auto log = runCase({line, "20 X=1", "30 X=2"});
    assert(runtimeFailed && programState == IDLE && log.find("at line 10") != std::string::npos);
    assert(findVariable("X") < 0 && gosubStackPtr == -1);
  }
  runCase({"10 GOSUB 30", "20 END", "30 GOSUB 999"});
  assert(runtimeFailed && gosubStackPtr == 0 && gosubStack[0].resume.line == 0 && gosubStack[0].resume.offset == -1);
  auto ok = runCase({"10 IF 0 THEN 999 ELSE 30", "20 END", "30 GOSUB 50",
                     "40 GOTO 20", "50 PRINT 7", "60 RETURN"});
  assert(ok == "7.000000\n" && !runtimeFailed && gosubStackPtr == -1);
  std::cout << "Loop setup, REM and jump checks passed.\n";

  // Stage 2: match keywords only at token boundaries.
  auto words = runCase({"10 IF LEN(\"THEN\")=4 tHeN ELSEVAR=42 ELSE ELSEVAR=0",
                        "20 IF 1 THEN PRINT \"ELSE\" ELSE PRINT 0",
                        "30 TOTAL=1:STEPVAL=2",
                        "40 FOR I=TOTAL to STEPVAL sTeP 1", "50 PRINT I", "60 NEXT I",
                        "70 WHILE 0", "80 WENDY=1", "90 PRINT 99",
                        "100 WHILE 1", "110 WEND", "120 wEnD", "130 PRINT ELSEVAR"});
  assert(!runtimeFailed && words == "ELSE\n1.000000\n2.000000\n42.000000\n");
  assert(findVariable("WENDY") == -1);
  auto quoted = runCase({"10 FOR J=LEN(\"TO\") TO LEN(\"STEP\") STEP 2",
                         "20 PRINT J", "30 NEXT", "40 THENVAR=1",
                         "50 IF THENVAR THEN PRINT 8"});
  assert(!runtimeFailed && quoted == "2.000000\n4.000000\n8.000000\n");

  auto badIf = runCase({"10 IF 0 PRINT 42", "20 PRINT 99"});
  assert(runtimeFailed && badIf == "IF without THEN at line 10\n");
  storeLine("10 IF 0 THEN PRINT 42");
  startProgram();
  loop(); loop(); loop();
  assert(programState == IDLE && !runtimeFailed);
  auto missing = runCase({"10 X=1", "20 FOR I=1 TO 2", "30 X=X+1"});
  assert(runtimeFailed && missing == "FOR without NEXT at line 20\n");
  assert(forLoopStackPtr == -1);
  storeLine("40 NEXT I");
  startProgram();
  for (int i = 0; i < 12 && programState == RUNNING; ++i) loop();
  assert(!runtimeFailed && programState == IDLE && getVariableValue("X") == 3);
  for (auto bad : {"10 IF 1 THEN", "10 IF 1 THEN X=1 ELSE", "10 FOR I=1", "10 NEXT J"}) {
    auto diagnostic = runCase({bad, "20 X=8"});
    assert(runtimeFailed && diagnostic.find("at line 10") != std::string::npos);
    assert(findVariable("X") < 0);
  }

  for (auto line : {"10 PI=7", "10 LET e=1", "10 IF 1 THEN Pi=1",
                    "10 FOR E=1 TO 2", "10 INPUT pi", "10 DIM E(4)", "10 PI(2)=1"}) {
    auto error = runCase({line});
    assert(runtimeFailed && error == "Cannot modify numeric constant at line 10\n");
    assert(findVariable("PI") == -1 && findVariable("E") == -1);
    assert(programState == IDLE && forLoopStackPtr == -1 && !awaitingInputVarName.length());
  }
  processInput("pI=UNUSED+1");
  assert(runtimeFailed && findVariable("UNUSED") == -1);
  auto allowed = runCase({"10 PIE=7:PI$=\"ok\":E$=\"!\"",
                          "20 PRINT PIE;PI$;E$", "30 PRINT PI", "40 PRINT E"});
  assert(!runtimeFailed && allowed == "7.000000ok!\n3.141593\n2.718282\n");
  std::cout << "Stage 2 keyword, structure and constant checks passed.\n";

  auto inlineLoop = runCase({"10 FOR I=1 TO 3:PRINT I:NEXT I", "20 PRINT 99"});
  assert(inlineLoop == "1.000000\n2.000000\n3.000000\n99.000000\n");
  assert(programState == IDLE && !runtimeFailed && forLoopStackPtr == -1);

  auto nested = runCase({"10 X=0:FOR I=1 TO 2:FOR J=2 TO 1 STEP -1:X=X+1:NEXT J:NEXT I:PRINT X"});
  assert(nested == "4.000000\n" && !runtimeFailed && forLoopStackPtr == -1);
  auto mixed = runCase({"10 FOR I=1 TO 2:PRINT \"A:B\"", "20 NEXT I:PRINT 9"});
  assert(mixed == "A:B\nA:B\n9.000000\n");
  auto conditional = runCase({"10 IF 1 THEN FOR I=1 TO 2:PRINT I:NEXT I ELSE PRINT 8"});
  assert(conditional == "1.000000\n2.000000\n" && !runtimeFailed);

  auto calls = runCase({"10 GOSUB 30:PRINT 42:END", "30 GOSUB 50:PRINT 2:RETURN",
                        "50 PRINT 1:RETURN"});
  assert(calls == "1.000000\n2.000000\n42.000000\n" && gosubStackPtr == -1);
  auto branch = runCase({"10 A=1:IF A THEN GOSUB 40:PRINT 3 ELSE PRINT 4",
                         "20 IF A THEN PRINT 5 ELSE GOSUB 40:PRINT 6",
                         "30 END", "40 A=0:RETURN"});
  assert(branch == "3.000000\n6.000000\n" && !runtimeFailed);
  auto combo = runCase({"10 FOR I=1 TO 3:GOSUB 30:NEXT I:END",
                        "30 PRINT I:RETURN"});
  assert(combo == "1.000000\n2.000000\n3.000000\n" && gosubStackPtr == -1 && forLoopStackPtr == -1);
  std::cout << "Inline FOR and GOSUB continuation checks passed.\n";

  auto empty = runCase({"10 FOR I=3 TO 1", "20 PRINT I", "30 NEXT I",
                        "40 FOR J=1 TO 3 STEP -1:PRINT J:NEXT:PRINT 9"});
  assert(empty == "9.000000\n" && !runtimeFailed && forLoopStackPtr == -1);
  assert(getVariableValue("I") == 3 && getVariableValue("J") == 1);
  auto equal = runCase({"10 FOR I=2 TO 2:PRINT I:NEXT I",
                        "20 FOR J=1 TO 1 STEP -0.00001:PRINT J:NEXT J"});
  assert(equal == "2.000000\n1.000000\n" && !runtimeFailed);
  auto skipped = runCase({"10 FOR I=2 TO 1:FOR J=1 TO 2:PRINT 1/0",
                          "20 PRINT \"text:NEXT I\":NEXT J",
                          "30 REM NEXT I:PRINT 99", "40 ' NEXT I",
                          "50 INPUT X", "60 NEXT i:PRINT 7"});
  assert(skipped == "7.000000\n" && !runtimeFailed && findVariable("X") < 0);
  assert(findVariable("J") < 0 && forLoopStackPtr == -1);
  auto inner = runCase({"10 FOR I=1 TO 2:FOR J=0 TO I STEP -1:PRINT 9:NEXT J:PRINT I:NEXT I"});
  assert(inner == "1.000000\n2.000000\n" && !runtimeFailed && forLoopStackPtr == -1);
  auto inBranch = runCase({"10 IF 1 THEN FOR I=3 TO 1:PRINT 9:NEXT I:PRINT 4 ELSE PRINT 5"});
  assert(inBranch == "4.000000\n" && !runtimeFailed);
  auto noNext = runCase({"10 FOR I=3 TO 1", "20 PRINT 5"});
  assert(runtimeFailed && noNext == "FOR without NEXT at line 10\n");
  auto wrongNext = runCase({"10 FOR I=3 TO 1", "20 NEXT J:PRINT 9"});
  assert(runtimeFailed && wrongNext == "NEXT without matching FOR at line 10\n");
  std::cout << "Empty and equal FOR range checks passed.\n";
}
