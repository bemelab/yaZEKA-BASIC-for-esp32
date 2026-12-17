#pragma once

#include <Arduino.h>

// Expression cache - stores postfix form to avoid re-parsing
#define MAX_EXPR_CACHE 100
struct ExprCache {
  String infix;
  String postfix;
};

extern ExprCache exprCache[MAX_EXPR_CACHE];
extern int exprCacheCount;

class Calculator {
  public:
    String toPostfix(String i, bool* dynamic = nullptr, bool speculative = false);
    double evaluatePostfix(const String& p, bool isRad);
    static bool isFunc(const String& t);
  private:
    int getPrecedence(String o);
};

extern Calculator calculator;
