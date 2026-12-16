// Diagnostic transcript for review 96. Run separately from the assertion suite.
#include "Console.h"
#include "Program.h"
#include "Variables.h"
#include <iostream>
#include <sstream>

void loop();

int main() {
  for (const char* command : {
      "LEN(\"A=B\")", "PRINT LEN(\"A=B\")",
      "PRINT 1/0+GHOST", "PRINT 1/0+LEN(GHOST$)",
      "PRINT 1/0+LEN(SPACE$(256))",
      "PRINT LEN(SPACE$(256))+1/0",
      "PRINT VAL(\"12x\")", "PRINT MILLIS(7)",
      "PRINT 1=1", "PRINT 1 AND 0 OR 1",
      "PRINT 1+(2,3)", "PRINT 1E5",
      "PRINT LEN(CHR$(0))", "PRINT 1/0+VAL(\"3\")",
      "PRINT 10^309", "PRINT FACT(-0.5)",
      "PRINT 1/0+INSTR(A$,B$)",
      "A=1\\10 IF A THEN PRINT 42 ELSE PRINT 7\\RUN",
      "10 FOR I=1 TO 2\\20 IF I=1 THEN GOSUB 60\\30 NEXT\\40 END\\60 RETURN\\RUN"
  }) {
    std::ostringstream log;
    auto out = std::cout.rdbuf(log.rdbuf());
    newProgram();
    log.str("");
    processInput(command);
    for (int i = 0; i < 100 && programState == RUNNING; ++i) loop();
    std::cout.rdbuf(out);
    std::string result = log.str();
    for (char& c : result) if (c == '\n') c = '|';
    std::cout << command << " -> " << result << " failed=" << runtimeFailed << " names=";
    for (int i = 0; validVariableIndex(i); ++i) std::cout << variables[i].name << ",";
    std::cout << std::endl;
    if (programState == RUNNING) return 2;
  }
}
