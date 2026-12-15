#include "Console.h"
#include "Program.h"
#include <cassert>
#include <fstream>
#include <sstream>

void loop();

void stackChecks() {
  for (std::string kind : {"while", "gosub", "for"}) {
    for (int depth : {32, 33, 34}) {
      const auto stem = kind == "for" && depth == 32
                            ? "for_next_32"
                            : kind + "_depth_" + std::to_string(depth);
      for (int mode = 0; mode <= (kind == "gosub" ? 2 : 1); ++mode) {
        std::ifstream file("test/" + stem + ".bas");
        assert(file);
        newProgram();
        std::string line;
        while (std::getline(file, line)) {
          if (mode == 1)
            line += ":REM";
          if (mode == 2 && line.find("GOSUB") != std::string::npos)
            line.insert(line.find("GOSUB"), "IF 1 THEN ");
          storeLine(line);
        }
        std::ostringstream log;
        auto prev = std::cout.rdbuf(log.rdbuf());
        startProgram();
        int peak = 0;
        for (int i = 0; i < 500 && programState == RUNNING; ++i) {
          loop();
          const int top = kind == "while"   ? whileLoopStackPtr
                          : kind == "gosub" ? gosubStackPtr
                                            : forLoopStackPtr;
          peak = std::max(peak, 1 + top);
        }
        std::cout.rdbuf(prev);
        std::string expected = kind == "while"   ? "2.000000"
                               : kind == "gosub" ? "32.000000"
                                                 : "4.000000";
        if (depth > 32)
          expected = kind == "while"   ? "WHILE stack overflow at line 340"
                     : kind == "gosub" ? "GOSUB stack overflow at line 1030"
                                       : "FOR stack overflow at line 330";
        assert(log.str() == expected + "\n" && peak == 32 &&
               programState == IDLE);
        assert(runtimeFailed == (depth > 32));
        assert(forLoopStackPtr == -1 && whileLoopStackPtr == -1 &&
               gosubStackPtr == -1);
      }
    }
  }
  std::cout << "21 stack scenarios passed.\n";
}
