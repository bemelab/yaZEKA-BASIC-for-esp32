#pragma once
#include "Listing.h"

void precompileLine(const SourceLine& row);
void resetPrecompiled();
bool precompiledPostfix(const String& text, String& postfix, const uint8_t** code = nullptr);
size_t encodeNumericPostfix(const String& postfix, uint8_t* out, size_t limit);
