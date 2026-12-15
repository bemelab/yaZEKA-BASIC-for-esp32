#include "Console.h"
#include "Program.h"
#include "Variables.h"
#include <cassert>
#include <sstream>

void loop();

static std::string sendLine(const std::string& line, const char* ending = "\r\n") {
  std::ostringstream log;
  auto previous = std::cout.rdbuf(log.rdbuf());
  Serial.incoming = line + ending;
  while (Serial.available()) loop();
  for (int i = 0; i < 12 && programState == RUNNING; ++i) loop();
  std::cout.rdbuf(previous);
  return log.str();
}

void inputChecks() {
  newProgram();
  assert(sendLine("PRINT \"A\\X=42\\B\"").find("\nA\\X=42\\B\n") != std::string::npos);
  assert(findVariable("X") == -1);
  sendLine(R"(10 PRINT "C:\TEMP\A"\20 PRINT 2)");
  assert(programSize == 2 && programLines[0] == "PRINT \"C:\\TEMP\\A\"");
  assert(sendLine("RUN").find("C:\\TEMP\\A\n2.000000") != std::string::npos);
  assert(sendLine("PRINT 1\\PRINT 2").find("1.000000\n2.000000") != std::string::npos);

  newProgram();
  storeLine("10 INPUT N");
  storeLine("20 PRINT N");
  sendLine("RUN");
  assert(programState == AWAIT_INPUT);
  assert(sendLine("break").find("*** BREAK ***") != std::string::npos);
  assert(programState == IDLE && !awaitingInputVarName.length());
  assert(sendLine("PRINT 7").find("7.000000") != std::string::npos);
  sendLine("RUN");
  sendLine("");
  assert(programState == AWAIT_INPUT);
  assert(sendLine("2+3").find("5.000000") != std::string::npos);
  sendLine("RUN");
  newProgram();
  assert(programState == IDLE && !awaitingInputVarName.length());
  storeLine("10 GOTO 10");
  sendLine("RUN");
  assert(programState == RUNNING);
  sendLine("BREAK");
  assert(programState == IDLE);

  newProgram();
  storeLine("10 INPUT \"Name? \";A$");
  storeLine("20 PRINT \"Result=\";A$");
  for (auto ending : {"\r\n", "\n", "\r"}) {
    for (std::string value : {"Ada Lovelace", "123", "  Ada  ", "", "2+3", "A\\X=42\\B"}) {
      assert(sendLine("RUN", ending).find("Name? ") != std::string::npos);
      assert(programState == AWAIT_INPUT && awaitingInputVarName == "A$");
      auto output = sendLine(value, ending);
      assert(!runtimeFailed && programState == IDLE && !awaitingInputVarName.length());
      assert(output.find("Result=" + value + "\n") != std::string::npos);
      assert(getStringValue("A$") == value && findVariable("X") == -1);
    }
  }
  sendLine("RUN");
  sendLine("BREAK");
  assert(programState == IDLE && !awaitingInputVarName.length());
  sendLine("RUN");
  sendLine(std::string(255, 'Z'));
  sendLine("RUN");
  assert(sendLine(std::string(256, 'Y')).find("String too long") != std::string::npos);
  assert(programState == IDLE && !awaitingInputVarName.length());
  assert(getStringValue("A$") == std::string(255, 'Z'));
  std::cout << "Quoted separators, cancellation and INPUT checks passed.\n";

  newProgram();
  storeLine("10 INPUT A:PRINT A:INPUT B$:PRINT B$");
  storeLine("20 PRINT 99");
  sendLine("RUN");
  assert(programState == AWAIT_INPUT);
  assert(sendLine("42").find("42.000000") != std::string::npos);
  assert(programState == AWAIT_INPUT && awaitingInputVarName == "B$");
  assert(sendLine("A:B").find("\nA:B\n99.000000") != std::string::npos);
  assert(programState == IDLE && !runtimeFailed);
  newProgram();
  storeLine("10 IF 1 THEN INPUT A:PRINT A ELSE PRINT 88");
  sendLine("RUN");
  auto response = sendLine("7");
  assert(response.find("7.000000") != std::string::npos && response.find("88") == std::string::npos);
  newProgram();
  storeLine("10 FOR I=1 TO 2:GOSUB 30:NEXT I:END");
  storeLine("30 INPUT A:PRINT A+I:RETURN");
  sendLine("RUN");
  assert(sendLine("5").find("6.000000") != std::string::npos);
  assert(sendLine("6").find("8.000000") != std::string::npos);
  assert(programState == IDLE && gosubStackPtr == -1 && forLoopStackPtr == -1);
  sendLine("RUN");
  sendLine("BREAK");
  assert(programState == IDLE && pendingInput.end == 0 && resumePosition.end == 0);
  assert(sendLine("PRINT 77").find("77.000000") != std::string::npos);
  std::cout << "Inline INPUT continuation checks passed.\n";
}
