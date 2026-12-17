// Standalone serial bridge for tools/test_transfer.py.
#include "Console.h"
#include <iostream>

int main() {
  std::string line;
  while (std::getline(std::cin,line)) {
    Serial.incoming = line + "\r";
    while (Serial.available()) pollSerial();
  }
}
