#include "Calculator.h"
#include "Console.h"
#include "Program.h"
#include "Variables.h"
#include <cassert>
#include <random>
#include <sstream>

void loop();

void stressChecks() {
  std::mt19937 rng(11942);
  std::ostringstream output;
  auto old = std::cout.rdbuf(output.rdbuf());
  newProgram();
  const std::string alphabet = "0123456789.+-*/%^(),!<>= ABC$";
  for (int i = 0; i < 2000; ++i) {
    // Insert an illegal token at a random position in an arithmetic expression.
    std::string expr;
    int length = rng() % 100;
    while (length--)
      expr += alphabet[rng() % alphabet.size()];
    expr.insert(rng() % (expr.size() + 1), "@");
    processInput("X=19");
    processInput("X=" + expr);
    assert(runtimeFailed && getVariableValue("X") == 19);
    processInput("X=X+1");
    assert(!runtimeFailed && getVariableValue("X") == 20);
    output.str("");
  }
  for (int i = 0; i < 1000; ++i) {
    newProgram();
    const int n = rng() % 8;
    const int m = 1 + rng() % 4;
    const std::string start = "I=0:WHILE I<" + std::to_string(n);
    const std::string body =
        "FOR J=1 TO " + std::to_string(m) + ":A(31)=A(31)+1:NEXT J:I=I+1";
    storeLine("10 DIM A(31):S$=SPACE$(255)");
    if (rng() % 2) {
      storeLine("20 IF 1 THEN " + start + ":" + body +
                ":WEND:X=A(31) ELSE X=-1");
    } else {
      storeLine("20 " + start);
      storeLine("30 " + body);
      storeLine("40 WEND:X=A(31)");
    }
    startProgram();
    for (int step = 0; step < 100 && programState == RUNNING; ++step)
      loop();
    assert(!runtimeFailed && programState == IDLE && findVariable("X") >= 0);
    assert(getVariableValue("X") == n * m && forLoopStackPtr == -1 &&
           whileLoopStackPtr == -1);
    const int s = findVariable("S$");
    const int a = findVariable("A");
    assert(s >= 0 && a >= 0 && variables[s].strValue.size() == 255);
    newProgram();
    assert(!variables[a].arrayData && !variables[s].strValue.size() &&
           !exprCacheCount);
    assert(variables[s].strValue.capacity() == String().capacity());
    assert(programLines[1].capacity() == String().capacity());
    assert(exprCache[0].postfix.capacity() == String().capacity());
    output.str("");
  }
  std::cout.rdbuf(old);
  std::cout << "2000 malformed expressions and 1000 mixed-loop reset cycles "
               "passed.\n";
}
