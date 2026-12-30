#include <utility>
#include <cstring>
#include "Program.h"
#include "Variables.h"
#include "Calculator.h"

Variable variables[MAX_VARIABLES];
int variableCount = 0;
static_assert(MAX_VARIABLES <= 128, "Variable indices must fit in int8_t");

bool BASIC_HOT validVariableIndex(int index) {
  return index >= 0 && index < variableCount;
}

// =================================================================
// VARIABLE INDEX CACHE - for fast repeated access
// =================================================================
#define VAR_CACHE_SIZE 32
struct VarCacheEntry {
  String name;
  int8_t index;
};
VarCacheEntry varCache[VAR_CACHE_SIZE];
int varCacheCount = 0;

// Fast variable index lookup with caching
int findVariableFast(const String& name) {
  // Check cache first (most recent variables)
  for (int i = 0; i < varCacheCount; i++) {
    if (varCache[i].name == name) {
      return varCache[i].index;
    }
  }

  // Not in cache - search main array
  for (int i = 0; i < variableCount; i++) {
    if (variables[i].name == name) {
      // Add to cache
      if (varCacheCount < VAR_CACHE_SIZE) {
        varCache[varCacheCount].name = name;
        varCache[varCacheCount].index = i;
        varCacheCount++;
      } else {
        // Cache full - replace oldest (index 0)
        for (int j = 0; j < VAR_CACHE_SIZE - 1; j++) {
          varCache[j] = varCache[j + 1];
        }
        varCache[VAR_CACHE_SIZE - 1].name = name;
        varCache[VAR_CACHE_SIZE - 1].index = i;
      }
      return i;
    }
  }
  return -1;
}

void clearVarCache() {
  varCacheCount = 0;
}

// The optional string suffix does not count toward the base name limit.
bool isValidVarName(const String& name) {
  const int length = (int)name.length() - (name.endsWith("$") ? 1 : 0);
  if (length < 1 || length > MAX_VAR_NAME_LEN || !isAlpha(name.charAt(0))) return false;
  for (int i = 1; i < length; ++i) {
    if (!isalnum(name.charAt(i))) return false;
  }
  return true;
}

// Function spellings with a trailing dollar sign remain independent string names.
bool checkWritableName(const String& name) {
  if (name.equalsIgnoreCase("PI") || name.equalsIgnoreCase("E")) {
    runtimeError("Cannot modify numeric constant");
    return false;
  }
  if (Calculator::isFunc(name) || name.equalsIgnoreCase("AND") ||
      name.equalsIgnoreCase("OR") || name.equalsIgnoreCase("XOR")) {
    runtimeError("Reserved numeric name");
    return false;
  }
  return true;
}

// Find or create variable, returns index - uses cache
int getOrCreateVariable(String name) {
  if (!checkWritableName(name)) return -1;
  if (!isValidVarName(name)) {
    runtimeError("Invalid variable name");
    return -1;
  }
  if (runtimeFailed) return -1;
  name.toUpperCase();

  // Check cache first
  int idx = findVariableFast(name);
  if (idx >= 0) return idx;

  // Not found - create new
  if (variableCount >= MAX_VARIABLES) {
    runtimeError("Variable limit exceeded");
    return -1;
  }
  idx = variableCount;
  if (!variables[idx].name.reserve(name.length())) {
    runtimeError("Out of memory");
    return -1;
  }
  variables[idx].name = name;
  if (variables[idx].name != name) {
    runtimeError("Out of memory");
    return -1;
  }
  variables[idx].value = 0;
  variables[idx].strValue = "";
  variables[idx].arrayData = NULL;
  variables[idx].totalSize = 0;
  variables[idx].numDims = 0;
  variables[idx].dims[0] = 0;
  variables[idx].dims[1] = 0;
  variables[idx].dims[2] = 0;
  variableCount++;

  // Add to cache
  if (varCacheCount < VAR_CACHE_SIZE) {
    varCache[varCacheCount].name = name;
    varCache[varCacheCount].index = idx;
    varCacheCount++;
  }

  return idx;
}

// Numeric postfix already contains uppercase names. Bind without making
// temporary Strings or populating the interactive name cache.
int findPostfixVariable(const char* uppercaseName, size_t length) {
  for (int i = 0; i < variableCount; ++i) {
    const auto& name = variables[i].name;
    if (name.length() == length && !std::memcmp(name.c_str(), uppercaseName, length)) return i;
  }
  return -1;
}

// Get variable index (returns -1 if not found) - uses cache
int findVariable(String name) {
  name.toUpperCase();
  return findVariableFast(name);
}

// Get variable value by name - uses cache
double getVariableValue(String name) {
  name.toUpperCase();
  int idx = findVariableFast(name);
  if (idx >= 0) return variables[idx].value;
  idx = getOrCreateVariable(name);
  if (idx >= 0) return variables[idx].value;
  return 0;
}

// Set variable value by name - uses cache
void setVariableValue(String name, double value) {
  if (runtimeFailed) return;
  name.toUpperCase();
  int idx = findVariableFast(name);
  if (idx >= 0) {
    variables[idx].value = value;
    return;
  }
  idx = getOrCreateVariable(name);
  if (idx >= 0) variables[idx].value = value;
}

// Get string variable value
#ifndef ARDUINO
int stringReadsByValue = 0;
#endif
String getStringValue(String name) {
#ifndef ARDUINO
  ++stringReadsByValue;
#endif
  name.toUpperCase();
  int idx = findVariableFast(name);
  if (idx >= 0) return variables[idx].strValue;
  idx = getOrCreateVariable(name);
  if (idx >= 0) return variables[idx].strValue;
  return "";
}

// Set string variable value
void setStringValue(String name, const String& value) {
  if (runtimeFailed) return;
  if (value.length() > MAX_STRING_LEN) {
    runtimeError("String too long");
    return;
  }
  name.toUpperCase();
  int idx = findVariableFast(name);
  String staged;
  if (value.length() && !staged.reserve(value.length())) {
    runtimeError("Out of memory");
    return;
  }
  staged = value;
  if (staged != value) {
    runtimeError("Out of memory");
    return;
  }
  if (idx < 0) idx = getOrCreateVariable(name);
  if (idx >= 0) variables[idx].strValue = std::move(staged);
}

// Clear all variables
void clearVariables() {
  for (int i = 0; i < variableCount; i++) {
    if (variables[i].arrayData != NULL) {
      delete[] variables[i].arrayData;
      variables[i].arrayData = NULL;
    }
    variables[i].totalSize = 0;
    variables[i].numDims = 0;
    variables[i].dims[0] = 0;
    variables[i].dims[1] = 0;
    variables[i].dims[2] = 0;
    releaseText(variables[i].strValue);
    variables[i].name = "";
    variables[i].value = 0;
  }
  variableCount = 0;
  clearVarCache();  // Clear variable cache too
}
