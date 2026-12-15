#include "BasicConfig.h"
#include "Calculator.h"
#include "Console.h"
#include "Expressions.h"
#include "Program.h"
#include "Variables.h"
#include <cassert>

void loop();

static void check(const String& expr, double expected) {
  for (int pass = 0; pass < 2; ++pass) {
    double result = evalExprFast(expr, true);
    assert(!runtimeFailed && fabs(result - expected) < 1e-12);
  }
  assert(fabs(evalUncached(expr, true) - expected) < 1e-12 && !runtimeFailed);
}

static void checkComparison(const String& left, const String& right, int order) {
  check(left + "=" + right, order == 0);
  check(left + "<>" + right, order != 0);
  check(left + "<" + right, order < 0);
  check(left + ">" + right, order > 0);
  check(left + "<=" + right, order <= 0);
  check(left + ">=" + right, order >= 0);
}

static void poleChecks() {
  for (bool rad : {true, false}) {
    for (auto expr : {"TAND(90)", "SECD(-270)", "CSCD(180)", "COTD(-360)",
                      rad ? "TAN(PI/2)" : "TAN(90)", rad ? "SEC(-PI/2)" : "SEC(-90)",
                      rad ? "CSC(PI)" : "CSC(180)", rad ? "COT(-PI)" : "COT(-180)"}) {
      runtimeFailed = false;
      evalExprFast(expr, rad);
      assert(runtimeFailed && "Undefined trigonometric pole accepted");
      runtimeFailed = false;
      evalUncached(expr, rad);
      assert(runtimeFailed);
    }
    runtimeFailed = false;
    for (auto expr : {"TAND(89.9)", "TAND(90.1)", "SECD(89.999999999)",
                      "CSCD(180.000000001)", "COTD(90)", "TAND(0)",
                      rad ? "TAN(PI/2+0.000000000001)" : "TAN(90.000000001)"}) {
      assert(std::isfinite(evalExprFast(expr, rad)) && !runtimeFailed);
    }
  }
  setVariableValue("X", 42);
  processInput("X=TAND(90)");
  assert(runtimeFailed && getVariableValue("X") == 42);
  processInput("X=7");
  assert(!runtimeFailed && getVariableValue("X") == 7);
}

void mathChecks() {
  extern int evaluatorRuns;
  newProgram();
  evaluatorRuns = 0;
  for (int i = 0; i < 5; ++i)
    assert(evalExprFast("SQRT(144)+2^5+ABS(-3)+COS(0)", true) == 48);
  assert(evaluatorRuns == 1);
  assert(fabs(evalExprFast("SIN(90)", false)-1) < 1e-12);
  assert(fabs(evalExprFast("SIN(90)", true)-sin(90.0)) < 1e-12);
  assert(fabs(evalExprFast("SIN(90)", false)-1) < 1e-12);
  for (auto expr : {"MILLIS", "RND(1)"}) {
    evaluatorRuns = 0;
    evalExprFast(expr, true);
    evalExprFast(expr, true);
    assert(!runtimeFailed && evaluatorRuns == 2);
  }
  for (int i = 0; i < 2; ++i) {
    runtimeFailed = false;
    evalExprFast("1/0", true);
    assert(runtimeFailed);
  }

  extern int cacheProbes;
  newProgram();
  for (int i = 0; i < MAX_EXPR_CACHE; ++i)
    evalExprFast(std::to_string(1000+i), true);
  cacheProbes = 0;
  for (int i = 0; i < MAX_EXPR_CACHE; ++i)
    assert(evalExprFast(std::to_string(1000+i), true) == 1000+i);
  assert(cacheProbes < 5 * MAX_EXPR_CACHE);
  newProgram();
  for (int i = 0; i < MAX_EXPR_CACHE * 3; ++i) {
    String expr = std::to_string(10000 + i);
    assert(evalExprFast(expr, true) == 10000 + i);
    assert(exprCache[i % MAX_EXPR_CACHE].infix == expr);
    if (i >= 50) {
      assert(evalExprFast(std::to_string(9950 + i), true) == 9950 + i);
      assert(evalExprFast(expr, true) == 10000 + i);
    }
  }
  for (int fill : {0, 50, MAX_EXPR_CACHE}) {
    newProgram();
    for (int i = 0; i < fill; ++i) evalExprFast(std::to_string(1000 + i), true);
    assert(exprCacheCount == fill && !runtimeFailed);
    poleChecks();
    check("16777217-16777216", 1);
    check("1.0000000001-1", 1e-10);
    String sum = "1";
    for (int n = 2; n <= 150; ++n) {
      sum += "+1";
      if (n == 16 || n == 17 || n == 150) check(sum, n);
    }
    check("2*-3+4", -2);
    check("2^-3", 0.125);
    check("-2^2", -4);
    check("2^3^2", 512);
    check("MAX(2,MIN(3,5))", 3);
    check("HYPOT(3,4)", 5);
    check("ACOT(0)", PI_CONST/2);
    check("ACOTD(0)", 90);
    assert(fabs(evalExprFast("SIN(10^308)", false) -
                sin(fmod(1e308, 360.0) * PI_CONST / 180.0)) < 1e-12);
    for (auto expr : {"ACOT(0)", "ACOT(-0)"}) {
      assert(evalExprFast(expr, false)==90 && evalUncached(expr, false)==90);
    }
    check("RAD(10^308)/(10^308)", PI_CONST/180.0);
    check("DEG(10^306)/(10^306)", 180.0/PI_CONST);
    check("SIND(10^308)", sin(fmod(1e308,360.0)*PI_CONST/180.0));
    check("HYPOT(10^200,0)/(10^200)", 1);
    check("HYPOT(10^-200,0)/(10^-200)", 1);
    check("DEG(RAD(90))", 90);
    check("1 AND (0 OR 1)", 1);
    check("0", 0);
    check("SIN(PI/2)", 1);
    checkComparison("1", "1.00001", -1);
    checkComparison("-1", "-1.00001", 1);
    checkComparison("-0.00000001", "0", -1);
    checkComparison("0", "-0", 0);
    checkComparison("0.00009999", "0", 1);
    checkComparison("0.0001", "0", 1);
    checkComparison("0.00010001", "0", 1);
    checkComparison("-2", "-2", 0);
    setVariableValue("X", 23);
    for (auto bad : {"DEG(10^308)", "1+", "*2", "(1+2", "4)", "1..2", ".", "1 2", "2@3",
                     "1/0", "1%0", "SQRT(-1)", "MIN(1)", "SIN(1,2)", "1,2", "()"}) {
      processInput(String("X=") + bad);
      assert(runtimeFailed && getVariableValue("X") == 23);
    }
    processInput("X=7");
    assert(!runtimeFailed && getVariableValue("X") == 7);
    std::cout << "Math checks passed with " << fill << " initial cache entries.\n";
  }

  newProgram();
  std::string deep(STACK_SIZE + 1, '(');
  processInput("Z=" + deep + "1" + std::string(STACK_SIZE + 1, ')'));
  assert(runtimeFailed && findVariable("Z") < 0);
  for (String postfix : {"1 +", "1 2", "bogus"}) {
    runtimeFailed = false;
    calculator.evaluatePostfix(postfix, true);
    assert(runtimeFailed);
  }
  runtimeFailed = false;
  String many;
  for (int i = 0; i <= STACK_SIZE; ++i) many += "1 ";
  calculator.evaluatePostfix(many, true);
  assert(runtimeFailed);
  newProgram();
  storeLine("10 X=42");
  storeLine("20 X=3/0");
  storeLine("30 X=0");
  startProgram();
  for (int i = 0; i < 5 && programState == RUNNING; ++i) loop();
  assert(runtimeFailed && programState == IDLE && getVariableValue("X") == 42);
  processInput("X=7");
  assert(!runtimeFailed && getVariableValue("X") == 7);
  std::cout << "Expression error recovery passed.\n";
}
