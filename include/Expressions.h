#pragma once

#include <Arduino.h>

extern bool isRadiansMode;

int roundToInt(double v);
double evalExprFast(const String& expr, bool isRad);
void clearExprCache();

double evalUncached(const String& expr, bool isRad);

double evalPrepared(const String& expr, int8_t& hint);
