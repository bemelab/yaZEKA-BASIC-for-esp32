#pragma once

#include <stdint.h>

// 0x00 stays unassigned. Reserve 0xF0..0xFF for future two-byte bank codes.
// No bank is executable yet. Unknown codes follow the evaluator's error path.
constexpr uint8_t PostfixBankStart = 0xF0;
constexpr bool isPostfixBank(uint8_t type) { return type >= PostfixBankStart; }

struct PostfixToken {
  uint8_t type;
  union {
    int8_t varIndex;    // Base token: cached index or PT_CALL source offset.
    uint8_t subOpcode;  // Bank token only. Cannot also carry an index.
  };
};

static_assert(sizeof(PostfixToken) == 2, "Postfix cache requires two-byte tokens");
