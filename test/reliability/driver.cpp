#include "Program.h"
#include "Variables.h"
#include <iostream>
#include <iomanip>
#include <sstream>

void loop();

int main() {
  std::ios::sync_with_stdio(false);
  std::string line;
  std::ostringstream log;
  auto output = std::cout.rdbuf(log.rdbuf());
  while (std::getline(std::cin, line)) {
    if (line == "NEW") {
      newProgram();
    } else if (line == "RUN") {
      log.str("");
      startProgram();
      int steps = 0;
      while (programState == RUNNING && ++steps <= 500) loop();
      if (programState != IDLE) return 2;
      auto result = log.str();
      for (auto& c : result) if (c == '\n') c = '|';
      std::cout.rdbuf(output);
      std::cout << result << ';' << runtimeFailed << ',' << steps << ',' << pc
                << ',' << forLoopStackPtr << ',' << whileLoopStackPtr << ',' << gosubStackPtr;
      for (int i = 0; validVariableIndex(i); ++i) {
        auto& v = variables[i];
        std::cout << ';' << v.name << '=' << std::hexfloat << v.value << ',' << v.strValue;
        std::cout << ',' << v.numDims;
        for (int j = 0; j < v.numDims; ++j) std::cout << ',' << v.dims[j];
        for (int j = 0; j < v.totalSize; ++j) std::cout << ',' << v.arrayData[j];
      }
      std::cout << '\n';
      std::cout.rdbuf(log.rdbuf());
    } else {
      runtimeFailed = false;  // Match processInput at each edit.
      storeLine(line);
      if (runtimeFailed) return 3;
    }
  }
  std::cout.rdbuf(output);
}
