#include "Console.h"
#include "Program.h"
#include "Variables.h"
#include "Arrays.h"
#include "Expressions.h"
#include <cassert>
#include <chrono>
#include <sstream>

void loop();

static void run() {
  startProgram();
  for (int i = 0; i < 30 && programState == RUNNING; ++i) loop();
  assert(programState == IDLE);
}

static int linear(int target) {
  for (int i = 0; i < programSize; ++i)
    if (lineNumbers[i] == target) return i;
  return -1;
}

static double benchmark(int (*lookup)(int), int target) {
  volatile int key = target;
  volatile int result = 0;
  constexpr int count = 200000;
  auto start = std::chrono::steady_clock::now();
  for (int i = 0; i < count; ++i) result = lookup(key);
  auto elapsed = std::chrono::steady_clock::now() - start;
  assert(result == linear(target));
  return std::chrono::duration<double, std::nano>(elapsed).count() / count;
}

static void largeOutputChecks() {
  newProgram();
  std::ostringstream log;
  auto old = std::cout.rdbuf(log.rdbuf());
  processInput("PRINT FACT(13)");
  processInput("X=-4294967041");
  processInput("X*1");
  processInput("PRINT 4294967040;\"|\";4294967041");
  storeLine("10 PRINT 10^100");
  storeLine("20 PRINT -(10^100)");
  run();
  std::cout.rdbuf(old);
  assert(!runtimeFailed && getVariableValue("X") == -4294967041.0);
  assert(log.str() == "6227020800.000000\nX = -4294967041.000000\n"
                      "-4294967041.000000\n4294967040.000000|4294967041.000000\n"
                      "1.000000e+100\n-1.000000e+100\n");
}

void programChecks() {
  largeOutputChecks();
  newProgram();
  for (auto name : {"A", "ABC12345", "A$", "ABC12345$"}) assert(isValidVarName(name));
  for (auto name : {"", "$", "1A", "A_B", "A$B", "ABC123456", "ABC123456$"})
    assert(!isValidVarName(name));
  processInput("abc12345=1");
  processInput("ABC12345$=\"X\"");
  assert(getVariableValue("ABC12345") == 1 && getStringValue("abc12345$") == "X");
  for (auto bad : {"ABC123456=7", "ABC123456$=\"Y\"", "A_B=1", "DIM ABC123456(2)"}) {
    processInput(bad);
    assert(runtimeFailed);
  }
  for (auto bad : {"10 INPUT ABC123456$", "10 FOR ABC123456=1 TO 2",
                   "10 ABC123456=1", "10 IF 1 THEN ABC123456=2"}) {
    storeLine(bad);
    run();
    assert(runtimeFailed);
  }
  newProgram();
  processInput("DIM A(2,3)");
  processInput("A(MAX(0,1),2)=7");
  assert(!runtimeFailed && getArrayValue2D("A",1,2) == 7);
  storeLine("10 LET N=N+1");
  storeLine("20 IF N=1 THEN A(1,2)=N+8");
  storeLine("30 X=N:LET Y=X+1");
  run();
  run();
  assert(!runtimeFailed && getVariableValue("X") == 2 && getVariableValue("Y") == 3);
  assert(getArrayValue2D("A",1,2) == 9);
  processInput("PREC 2");
  std::ostringstream log;
  auto out = std::cout.rdbuf(log.rdbuf());
  processInput("PRINT 1/3");
  std::cout.rdbuf(out);
  assert(log.str() == "0.33\n");
  newProgram();
  assert(!programSize && findVariable("A") == -1 && findVariable("N") == -1);
  assert(printPrecision == 2);
  processInput("PREC 6");

  for (int i = 1000; i > 0; --i) storeLine(std::to_string(i)+" REM");
  assert(programSize == 1000 && !runtimeFailed);
  storeLine("1001 REM");
  assert(runtimeFailed && programSize == 1000 && findLineIndex(1001) == -1);
  newProgram();
  for (int i = 500; i > 0; --i) storeLine(std::to_string(10*i)+" REM");
  assert(programSize == 500);
  storeLine("5010 REM");
  assert(programSize == 501 && findLineIndex(5010) == 500);
  storeLine("5010");
  storeLine("2500");
  assert(findLineIndex(2500) == -1 && findLineIndex(2510) == 249);
  storeLine("2500 GOSUB 4990");
  storeLine("10 GOTO 2500");
  storeLine("2510 END");
  storeLine("4990 X=55");
  storeLine("5000 RETURN");
  run();
  assert(!runtimeFailed && getVariableValue("X") == 55 && gosubStackPtr == -1);
  for (int i = 0; i <= 5010; ++i) assert(findLineIndex(i) == linear(i));
  std::cout << "Line lookup ns/call (target, linear, binary)\n";
  for (int key : {10,2500,5000,5010})
    std::cout << key << " " << benchmark(linear,key) << " " << benchmark(findLineIndex,key) << "\n";
  newProgram();
  std::cout << "Name, assignment, RUN, NEW and lookup checks passed.\n";
}
