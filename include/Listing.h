#pragma once
#include "BasicConfig.h"
#include <memory>

// Source spans are byte offsets. Preserve the original text for LIST and edits.
struct Instruction {
  // Six ten-bit offsets fit two words. These fields never go on the wire.
  static_assert(MAX_INPUT_LENGTH <= 1023 && MAX_PROGRAM_LINES <= 1023,
                "Widen instruction offsets before increasing these limits");
  uint32_t start : 10, end : 10, argument : 10;
  // For literal jumps thenAt holds the linked destination plus one.
  uint32_t limit : 10, thenAt : 10, elseAt : 10;
  uint8_t op;
  bool branch;
  String operand;  // Owned by the executable stream, independent of LIST.
};

#ifdef ARDUINO_ARCH_ESP32
static_assert(sizeof(Instruction) <= sizeof(String) + 12, "Check ESP32 instruction layout");
#endif

struct SourceLine {
  String text;
  int number = 0;
  uint16_t count = 0;
  uint16_t length = 0;
  std::unique_ptr<Instruction[]> code;
  bool compile();
};

class Listing {
  static constexpr int width = 16;
  std::unique_ptr<SourceLine[]> pages[(MAX_PROGRAM_LINES + width - 1) / width];
  SourceLine& item(int i) { return pages[i/width][i%width]; }
public:
  int count = 0;
  const SourceLine& operator[](int i) const;
  int lower(int number) const;
  bool put(int number, String&& text);
  void erase(int first, int last);
  void reset();
  void exchange(Listing& other);
};
extern Listing listing;
struct TextView { const String& operator[](int i) const { return listing[i].text; } };
struct NumberView { int operator[](int i) const { return listing[i].number; } };
extern const TextView programLines;
extern const NumberView lineNumbers;

void stripComments(String& line);
int statementEnd(const String& text, int start, int limit);
void executeBytecode(int start, int limit, bool branch);
void linkProgram();
void dispatch(const Instruction& instruction);
