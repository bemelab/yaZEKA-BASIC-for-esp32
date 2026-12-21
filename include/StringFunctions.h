#pragma once

#include <Arduino.h>

String evalStringExpr(String expr);
double numericStringCall(const String& name, const String& input, int& cursor, const uint16_t* ends = nullptr);
void printExpressions(const String& args);
int expressionSeparator(const String& text, int start, char delimiter, bool inCall = false);
