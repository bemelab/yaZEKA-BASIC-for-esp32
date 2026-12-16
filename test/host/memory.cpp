#include "Arrays.h"
#include "Console.h"
#include "Expressions.h"
#include "Program.h"
#include "Variables.h"
#include <cassert>
#include <new>

void loop();
void mathChecks();
void stackChecks();
void stressChecks();
void review4Checks();
int reviewChecks();
void stringChecks();
void inputChecks();
void programChecks();
void controlChecks();

// Only fail the requested double buffer. Leave the calculator stacks available.
static size_t failBytes = 0;
void *operator new[](size_t bytes, const std::nothrow_t &) noexcept {
  if (bytes == failBytes) {
    failBytes = 0;
    return nullptr;
  }
  try {
    return ::operator new[](bytes);
  } catch (...) {
    return nullptr;
  }
}

static void run() {
  startProgram();
  for (int i = 0; i < 20 && programState == RUNNING; ++i)
    loop();
  assert(programState == IDLE);
}

int main() {
  newProgram();
  processInput("X=7");
  failReserveLength = 21;
  processInput("X=12345678901234567890");
  assert(!failReserveLength && runtimeFailed && getVariableValue("X") == 7);
  failReserveLength = 7;
  processInput("NEWTEMP=1");
  assert(!failReserveLength && runtimeFailed && findVariable("NEWTEMP") < 0);
  processInput("NEWTEMP=1");
  assert(!runtimeFailed && getVariableValue("NEWTEMP") == 1);
  processInput("X=VAL(\"  -12.5kg\")");
  assert(!runtimeFailed && getVariableValue("X") == -12.5);
  processInput("X=VAL(\"text\")");
  assert(!runtimeFailed && getVariableValue("X") == 0);
  processInput("X=LEN(CHR$(0))");
  assert(!runtimeFailed && getVariableValue("X") == 0);
  processInput("X=FACT(4.9)");
  assert(!runtimeFailed && getVariableValue("X") == 24);
  // Two strings, one numeric scalar, a numeric array pointer, dimensions,
  // rank and element count. Allow tail padding for the host ABI.
  constexpr size_t payload = 2 * sizeof(String) + sizeof(double) +
      sizeof(double*) + (MAX_DIMENSIONS + 2) * sizeof(int);
  assert(sizeof(Variable) < payload + alignof(Variable));
  newProgram();
  for (int i = 0; i < MAX_VARIABLES; ++i)
    setVariableValue("V" + std::to_string(i), i + 1);
  assert(!runtimeFailed);
  processInput("V0=EXTRA+1");
  assert(runtimeFailed && findVariable("EXTRA") == -1);
  processInput("V0=EXTRA+1");
  assert(runtimeFailed && getVariableValue("V0") == 1);
  processInput("V0=V99");
  assert(!runtimeFailed && getVariableValue("V0") == 100);
  for (int i = 0; i < 50; ++i)
    evalExprFast(std::to_string(i), true);
  processInput("V0=EXTRA+2");
  assert(runtimeFailed && getVariableValue("V0") == 100);
  processInput("EXTRA=1");
  assert(runtimeFailed);
  processInput("DIM EXTRA(5)");
  assert(runtimeFailed);
  for (int i = 1; i < MAX_VARIABLES; ++i)
    assert(getVariableValue("V" + std::to_string(i)) == i + 1);

  newProgram();
  processInput("DIM A(2,3)");
  processInput("A(2,3)=42");
  assert(!runtimeFailed && getArrayValue2D("A", 2, 3) == 42);
  Variable &a = variables[findVariable("A")];
  double *original = a.arrayData;
  for (auto cmd :
       {"DIM A(0)", "DIM A(2,0)", "DIM A(2,3,-1)", "DIM A(1,,2)",
        "DIM A(1,2,3,4)", "DIM A(2147483647)", "DIM A(40000,40000,40000)",
        "DIM A(1/0)", "A(2147483647)=7", "A(0,4)=8", "A(3,0)=8", "A(1)=3"}) {
    processInput(cmd);
    assert(runtimeFailed && a.arrayData == original && a.totalSize == 12);
    assert(a.numDims == 2 && a.dims[0] == 3 && a.dims[1] == 4 &&
           a.arrayData[11] == 42);
  }
  failBytes = 48 * sizeof(double);
  processInput("DIM A(5,7)");
  assert(!failBytes && runtimeFailed && a.arrayData == original &&
         a.arrayData[11] == 42);
  processInput("DIM A(3)");
  assert(!runtimeFailed && a.numDims == 1 && a.totalSize == 4 &&
         a.arrayData[0] == 0);
  processInput("A(2)=77");
  original = a.arrayData;
  failBytes = 21 * sizeof(double);
  processInput("A(20)=88");
  assert(!failBytes && runtimeFailed && a.arrayData == original &&
         a.totalSize == 4);
  processInput("A(20)=88");
  assert(!runtimeFailed && a.totalSize == 21 && a.arrayData[2] == 77);
  assert(a.arrayData[19] == 0 && a.arrayData[20] == 88);
  failBytes = 18 * sizeof(double);
  processInput("DIM B(17)");
  assert(!failBytes && runtimeFailed && findVariable("B") < 0);
  for (auto cmd : {"10 DIM A(2,0)", "10 DIM A(2,0):REM"}) {
    storeLine(cmd);
    storeLine("20 A(2)=0");
    run();
    assert(runtimeFailed && a.arrayData[2] == 77);
  }
  newProgram();
  for (auto line : {"10 DIM A(2,3)", "10 DIM A(2,3):REM",
                    "10 IF 1 THEN DIM A(2,3)", "10 N=2:DIM A(N,3)"}) {
    newProgram();
    storeLine(line);
    storeLine("20 A(0,0)=7:A(2,3)=42");
    run();
    assert(!runtimeFailed && getArrayValue2D("A", 0, 0) == 7);
    assert(getArrayValue2D("A", 2, 3) == 42);
    assert(variables[findVariable("A")].totalSize == 12);
    processInput("A(2,4)=1");
    assert(runtimeFailed);
  }
  newProgram();
  storeLine("10 DIM B(2,3,4)");
  storeLine("20 B(2,3,4)=9");
  run();
  assert(!runtimeFailed && getArrayValue3D("B", 2, 3, 4) == 9);
  newProgram();
  assert(findVariable("B") < 0);
  std::cout << "Memory checks passed." << std::endl;
  mathChecks();
  stringChecks();
  inputChecks();
  programChecks();
  controlChecks();
  int failed = reviewChecks();
  stackChecks();
  stressChecks();
  review4Checks();
  extern void languageChecks();
  languageChecks();
  return failed ? 1 : 0;
}
