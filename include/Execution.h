#pragma once

#include <Arduino.h>

void executeNextBasicLine();
void executeAssignment(const String& line, bool echo);
void skipLoop(const String* counter, bool doLoop = false);
void executeRandomize(const String& args);
void invalidatePreparedHints(int index);
void clearPreparedLines();
bool executePreparedLine();
void executeNextCounter(const String& name, int boundIndex = -1);
void rememberAssignment(const String& line, const String& name, const String& rhs,
                        const String* subscript = nullptr);
void rememberNext(const String& line, const String& name);
void rememberCall(const String& line, int destination);
void callSubroutine(int destination);
void returnFromSubroutine();
