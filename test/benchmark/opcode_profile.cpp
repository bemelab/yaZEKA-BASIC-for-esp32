// MSVC host profile. Each fixture uses one statement per line.
#include "Program.h"
#include "Execution.h"
#include "Variables.h"
#include <chrono>
#include <iomanip>
#include <sstream>
#include <cstdlib>

using Clock = std::chrono::steady_clock;
struct Sample { long long visits = 0, ns = 0; };

static void profile(std::ostream& report, const char* name,
                    std::initializer_list<const char*> rows, double expected) {
  newProgram();
  for (auto row : rows) storeLine(row);
  Sample samples[32]{};
  if (runtimeFailed || programSize > 32) std::abort();
  for (int trial = 0; trial <= 5; ++trial) {
    clearRuntime();
    startProgram();
    int budget = 1000000;
    while (programState == RUNNING) {
      const int i = pc;
      if (--budget <= 0 || i < 0 || i >= programSize || listing[i].count != 1) std::abort();
      const auto start = Clock::now();
      executeNextBasicLine();
      const auto duration = Clock::now() - start;
      if (trial) {
        samples[i].ns += std::chrono::duration_cast<std::chrono::nanoseconds>(duration).count();
        ++samples[i].visits;
      }
    }
    if (programState != IDLE || runtimeFailed || getVariableValue("A") != expected) std::abort();
  }
  for (int i=0; i<programSize; ++i) {
    const auto& s = samples[i];
    if (!s.visits) std::abort();
    report << name << ',' << lineNumbers[i] << ',' << int(listing[i].code[0].op)
           << ',' << s.visits << ',' << s.ns / 1000000.0 << ','
           << s.ns / (1000.0*s.visits) << '\n';
  }
}

int main() {
  std::ostringstream sink;
  auto original = std::cout.rdbuf(sink.rdbuf());
  std::ostream report(original);
  report << "workload,line,opcode,visits,total_ms,ms_per_1000\n" << std::fixed << std::setprecision(6);
  profile(report,"numeric",{"10 DIM R(1)","20 A=0","30 FOR I=1 TO 10000",
    "40 R(1)=I","50 A=A+R(1)","60 NEXT I","70 END"},50005000);
  profile(report,"dynamic",{"10 S$=\"ABCD\"","20 A=0","30 FOR I=1 TO 10000",
    "40 A=A+LEN(S$)+VAL(\"12\")+ASC(S$)","50 NEXT I","60 END"},810000);
  profile(report,"control",{"10 A=0","20 WHILE A<10000","30 GOSUB 60",
    "40 WEND","50 END","60 A=A+1","70 RETURN"},10000);
  std::cout.rdbuf(original);
}
