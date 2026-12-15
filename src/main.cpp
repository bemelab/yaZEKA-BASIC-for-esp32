#include "BasicConfig.h"
#include "Console.h"
#include "Execution.h"
#include "Expressions.h"
#include "Program.h"

void setup() {
  Serial.begin(9600);
  while (!Serial) { ; }

  randomSeed(esp_random());

  newProgram();
  Serial.print("\n--- yaZEKA BASIC v");
  Serial.print(YAZEKA_VERSION);
  Serial.println(" ---");
  Serial.println("Type HELP for commands");
  Serial.println("-------------------------------------");
  isRadiansMode = true;
  Serial.println("Ready.");
}

void loop() {
  if (programState == RUNNING) {
    executeNextBasicLine();
  }
  pollSerial();
}
