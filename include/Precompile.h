#pragma once
#include "Listing.h"

void precompileLine(const SourceLine& row);
void resetPrecompiled();
bool precompiledPostfix(const String& text, String& postfix);
