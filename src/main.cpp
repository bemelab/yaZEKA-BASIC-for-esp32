// yaZEKA BASIC for ESP32
// Programmer: bemelab
// Recorded project start: 2026-02-06 14:59:08 UTC+03:00 (first Git commit, 4d0fc1f)

#include "BasicConfig.h"
#include "Console.h"
#include "Execution.h"
#include "Expressions.h"
#include "Program.h"

void setup() {
#ifdef ARDUINO_ARCH_ESP32
  Serial.setRxBufferSize(2048);
#endif
  Serial.begin(consoleBaud());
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
