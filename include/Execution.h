#pragma once

#include <Arduino.h>

void executeNextBasicLine();
void executeSingleStatement(String line, int offset);
void executeStatements(const String& text, int base, bool branch);
void executeAssignment(const String& line, bool echo);
void skipLoop(const String* counter);
void executeRandomize(const String& args);
void clearPreparedLines();
bool executePreparedLine();
void executeNextCounter(const String& name);
void rememberAssignment(const String& line, const String& name, const String& rhs,
                        const String* subscript = nullptr);
void rememberNext(const String& line, const String& name);
void rememberCall(const String& line, int destination);
void callSubroutine(int destination);
void returnFromSubroutine();
