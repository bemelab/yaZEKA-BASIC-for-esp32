#include "Calculator.h"
#include "Console.h"
#include "Program.h"
#include "Variables.h"
#include <cassert>
#include <sstream>

void loop();

static std::string runLines(std::initializer_list<const char *> lines) {
  newProgram();
  for (auto line : lines)
    storeLine(line);
  std::ostringstream out;
  auto old = std::cout.rdbuf(out.rdbuf());
  startProgram();
  for (int i = 0; i < 100 && programState == RUNNING; ++i)
    loop();
  std::cout.rdbuf(old);
  return out.str();
}

int reviewChecks() {
  int failures = 0;
  auto check = [&](bool ok, const char *label) {
    if (!ok) {
      std::cerr << "FAIL " << label << "\n";
      ++failures;
    }
  };
  check(runLines({"10 WHILE 0:PRINT 99", "20 WEND", "30 PRINT 7"}) ==
            "7.000000\n",
        "42 false body");
  check(runLines({"10 WHILE 0:INPUT X:WEND:PRINT 7"}) == "7.000000\n",
        "42 same line");
  check(runLines({"10 WHILE 0", "20 WEND:PRINT 7", "30 PRINT 8"}) ==
            "7.000000\n8.000000\n",
        "42 suffix");
  check(runLines({"10 WHILE 0:WHILE 1:X=3:WEND", "20 PRINT \"a:WEND\":REM WEND",
                  "30 WEND:PRINT 7"}) == "7.000000\n" &&
            findVariable("X") < 0,
        "42 nesting");
  check(runLines({"10 I=0:WHILE I<2", "20 I=I+1", "30 WEND", "40 PRINT I"}) ==
            "2.000000\n",
        "43 prefix");
  check(runLines({"10 N=N+1:IF N=1 THEN WHILE I<2", "20 I=I+1", "30 WEND",
                  "40 PRINT I"}) == "2.000000\n",
        "43 IF");
  check(runLines({"10 IF 0 THEN PRINT 9 ELSE WHILE I<2:I=I+1:WEND:PRINT I"}) ==
            "2.000000\n",
        "43 ELSE");
  check(runLines({"10 IF 1 THEN WHILE I<2:I=I+1:WEND:PRINT I ELSE PRINT 9"}) ==
            "2.000000\n",
        "43 branch limit");
  for (auto edit : {"10", "5 END", "20 END"}) {
    newProgram();
    storeLine("10 GOSUB 30:END");
    storeLine("20 X=8:RETURN");
    storeLine("30 GOTO 20");
    startProgram();
    loop();
    processInput(edit);
    check(programSize == 3 && programLines[1] == "X=8:RETURN" &&
              programState == RUNNING,
          "44 edit");
    for (int i = 0; i < 6 && programState == RUNNING; ++i)
      loop();
    check(!runtimeFailed && programState == IDLE &&
              getVariableValue("X") == 8 && gosubStackPtr == -1,
          "44 resume");
  }
  newProgram();
  processInput("2147483647 PRINT 7");
  for (auto bad : {"0 END", "2147483648 END", "9999999999999999999999", "0"}) {
    processInput(bad);
    check(runtimeFailed && programSize == 1 && programLines[0] == "PRINT 7",
          "45 line range");
  }
  processInput("2147483647");
  check(!runtimeFailed && !programSize, "45 delete maximum");
  for (auto head : {"10 FOR I=-(10^308) TO 10^308 STEP 10^308",
                    "10 FOR I=10^308 TO -(10^308) STEP -(10^308)"}) {
    auto out = runLines({head, "20 N=N+1", "30 NEXT I"});
    check(getVariableValue("N") == 3 && fabs(getVariableValue("I")) == 1e308,
          "46 endpoint");
    check(runtimeFailed && out.find("at line 30") != std::string::npos,
          "47 overflow");
  }
  auto excess = runLines(
      {"10 FOR I=10^308 TO 10^308 STEP 10^308", "20 NEXT I", "30 X=7"});
  check(runtimeFailed && excess.find("at line 20") != std::string::npos &&
            findVariable("X") < 0 && std::isfinite(getVariableValue("I")),
        "47 preserve");
  for (auto expr : {"10 PRINT HYPOT(10^200,0)/(10^200)",
                    "10 PRINT HYPOT(10^-200,0)/(10^-200)"})
    check(runLines({expr}) == "1.000000\n", "48 hypot");
  check(runLines({"10 RETURN"}) == "RETURN without GOSUB at line 10\n" &&
            runtimeFailed,
        "49 RETURN");
  processInput("10 END");
  startProgram();
  loop();
  check(!runtimeFailed && programState == IDLE, "49 recovery");
  runLines({"10 GOSUB 10"});
  check(runtimeFailed && gosubStackPtr == -1, "50 overflow flag");
  unsigned calls = seedCalls;
  for (auto arg : {"-1", "1/0", "4294967296", "1.5"}) {
    processInput(String("RANDOMIZE ") + arg);
    check(runtimeFailed && calls == seedCalls, "51 immediate");
    auto cmd = std::string("10 RANDOMIZE ") + arg;
    runLines({cmd.c_str()});
    check(runtimeFailed && calls == seedCalls, "51 numbered");
  }
  calls = seedCalls;
  runLines({"10 RANDOMIZE 4294967295", "20 RANDOMIZE"});
  check(!runtimeFailed && seedCalls == calls + 2, "51 valid seeds");
  newProgram();
  processInput("10 PRINT 123456");
  processInput("S$=SPACE$(255)");
  processInput("PRINT 12345+23456");
  newProgram();
  check(!programLines[0].length() && !variables[0].strValue.length() &&
            !exprCache[0].infix.length() && !exprCache[0].postfix.length(),
        "52 release");
  for (auto invalid : {"RAD BAD", "DEG BAD"}) {
    processInput(invalid);
    check(runtimeFailed, "53 immediate mode");
  }
  check(runLines({"10 WHILE 1:WEND BAD"}).find("Unexpected command argument") !=
            std::string::npos,
        "53 active WEND");
  check(runLines({"10 GOSUB 30:END", "30 RETURN ' comment"}) == "" &&
            !runtimeFailed,
        "53 comments");
  check(runLines({"10 FOR I=1 TO 1:FOR J=1 TO 2:NEXT K:NEXT I"}) ==
                "NEXT without matching FOR at line 10\n" &&
            runtimeFailed,
        "54 active mismatch");
  for (auto cmd : {"10 GOSUB 30", "10 WHILE 0", "10 WHILE 1"}) {
    runLines({cmd, "20 WEND BAD", "30 RETURN BAD"});
    check(runtimeFailed, "53 arguments");
  }
  check(runLines({"10 FOR I=2 TO 1:FOR J=1 TO 2:NEXT K:NEXT I:PRINT 7"}) ==
                "NEXT without matching FOR at line 10\n" &&
            runtimeFailed,
        "54 wrong inner name");
  check(runLines({"10 FOR I=2 TO 1:FOR J=1 TO 2:NEXT:NEXT I:PRINT 7"}) ==
            "7.000000\n",
        "54 bare NEXT");
  if (!failures)
    std::cout << "Review 3 checks passed.\n";
  return failures;
}
