#pragma once

#include <Arduino.h>

// Variable System - supports up to 100 variables with 8-char names
// String variables end with $ (e.g., A$, NAME$)
// =================================================================
#define MAX_VARIABLES 100
#define MAX_VAR_NAME_LEN 8
#define MAX_DIMENSIONS 3
#include "BasicConfig.h"

struct Variable {
  String name;
  double value;
  String strValue;
  double* arrayData;
  int dims[MAX_DIMENSIONS];
  int numDims;
  int totalSize;
};

extern Variable variables[MAX_VARIABLES];

bool isValidVarName(const String& name);
int getOrCreateVariable(String name);
int findVariable(String name);
int findPostfixVariable(const char* uppercaseName, size_t length);
double getVariableValue(String name);
void setVariableValue(String name, double value);
String getStringValue(String name);
void setStringValue(String name, const String& value);
void clearVariables();

bool validVariableIndex(int index);

bool checkWritableName(const String& name);
