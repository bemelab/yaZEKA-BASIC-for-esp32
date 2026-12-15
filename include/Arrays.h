#pragma once

#include <Arduino.h>

int arrayIndex(double value);
double getArrayValue(String name, int i1);
double getArrayValue2D(String name, int i1, int i2);
double getArrayValue3D(String name, int i1, int i2, int i3);
void setArrayValue(String name, int i1, double value);
void setArrayValue2D(String name, int i1, int i2, double value);
void setArrayValue3D(String name, int i1, int i2, int i3, double value);
double readArray(int index, int rank, const int* coords);
bool executeDim(String args);
