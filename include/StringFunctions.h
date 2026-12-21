#pragma once

#include <Arduino.h>

// With one argument, the last delimiter slot can encode the operand kind.
enum StringOperand : uint16_t { StringExpression = 0, StringLiteral, StringVariable };

String evalStringExpr(String expr);
double numericStringCall(const String& name, const String& input, int& cursor, const uint16_t* ends = nullptr);
void printExpressions(const String& args);
int expressionSeparator(const String& text, int start, char delimiter, bool inCall = false);
