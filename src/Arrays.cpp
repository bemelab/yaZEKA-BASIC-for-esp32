#include "Arrays.h"
#include "Variables.h"
#include "Expressions.h"
#include "Program.h"
#include <new>
#include <cmath>
#include <limits.h>

// A classic ESP32 without PSRAM has at most 320 KiB of data RAM.
// The allocator may reject smaller requests when the heap is fragmented.
static constexpr int maxElements = (320 * 1024) / sizeof(double);
static_assert(maxElements <= INT_MAX / sizeof(double), "Invalid array size limit");

static bool fail(const char* message) {
  runtimeError(message);
  return false;
}

static bool resizeArray(const String& name, int rank, const int* dims, bool preserve) {
  if (runtimeFailed) return false;
  int count = 1;
  for (int i = 0; i < rank; ++i) {
    if (dims[i] <= 0 || dims[i] > maxElements / count)
      return fail("Invalid array size");
    count *= dims[i];
  }

  // Allocate first. Failure must not consume a variable slot or discard old data.
#ifdef ARDUINO_ARCH_ESP32
  if (count * sizeof(double) > ESP.getMaxAllocHeap()) return fail("Out of memory");
#endif
  double* data = new (std::nothrow) double[count]();
  if (!data) return fail("Out of memory");
  const int index = getOrCreateVariable(name);
  if (index < 0) {
    delete[] data;
    return false;
  }
  Variable& array = variables[index];
  if (preserve && array.arrayData) {
    for (int i = 0; i < array.totalSize && i < count; ++i)
      data[i] = array.arrayData[i];
  }
  delete[] array.arrayData;
  array.arrayData = data;
  array.totalSize = count;
  array.numDims = rank;
  for (int i = 0; i < MAX_DIMENSIONS; ++i)
    array.dims[i] = i < rank ? dims[i] : 0;
  return true;
}

bool executeDim(String args) {
  args.trim();
  int lp = args.indexOf('(');
  if (lp <= 0 || !args.endsWith(")")) return fail("Invalid DIM");
  String name = args.substring(0, lp);
  name.trim();
  name.toUpperCase();
  if (!checkWritableName(name)) return false;
  if (!isValidVarName(name) || name.endsWith("$")) return fail("Invalid array name");
  int dims[MAX_DIMENSIONS] = {};
  int rank = 0, depth = 0, start = lp + 1;
  bool quoted = false;
  const int end = args.length() - 1;
  for (int i = start; i <= end; ++i) {
    char c = args.charAt(i);
    if (i < end) {
      if (c == '"') quoted = !quoted;
      if (quoted) continue;
      if (c == '(') ++depth;
      if (c == ')' && --depth < 0) return fail("Invalid DIM");
      if (c != ',' || depth != 0) continue;
    }
    if (quoted || depth || rank >= MAX_DIMENSIONS) return fail("Invalid DIM");
    String part = args.substring(start, i);
    part.trim();
    if (!part.length()) return fail("Invalid DIM");
    double value = evalExprFast(part, isRadiansMode);
    if (runtimeFailed) return false;
    if (!(value > 0 && value < maxElements) || value != trunc(value))
      return fail("Invalid array size");
    int size = static_cast<int>(value);
    // Index zero and the declared upper bound are both valid.
    dims[rank++] = size + 1;
    start = i + 1;
  }
  return resizeArray(name, rank, dims, false);
}

int BASIC_HOT arrayIndex(double value) {
  // Range-check before casting. This also rejects NaN and both infinities.
  if (!(value >= 0 && value < maxElements) || static_cast<int>(value) != value) {
    runtimeError("Invalid array index");
    return 0;
  }
  return static_cast<int>(value);
}

static int offsetOf(int index, int rank, const int* coords) {
  if (!validVariableIndex(index)) return -1;
  const Variable& array = variables[index];
  if (!array.arrayData || array.numDims != rank) return -1;
  int offset = 0;
  for (int i = 0; i < rank; ++i) {
    if (coords[i] < 0 || coords[i] >= array.dims[i]) return -1;
    offset = offset * array.dims[i] + coords[i];
  }
  return offset;
}

double readArray(int index, int rank, const int* coords) {
  int offset = offsetOf(index, rank, coords);
  if (offset < 0) {
    runtimeError("Invalid array index or rank");
    return NAN;
  }
  return variables[index].arrayData[offset];
}

double getArrayValue(String name, int i1) {
  return readArray(findVariable(name), 1, &i1);
}

double getArrayValue2D(String name, int i1, int i2) {
  const int coords[] = {i1, i2};
  return readArray(findVariable(name), 2, coords);
}

double getArrayValue3D(String name, int i1, int i2, int i3) {
  const int coords[] = {i1, i2, i3};
  return readArray(findVariable(name), 3, coords);
}

void setArrayValue(String name, int i1, double value) {
  if (runtimeFailed) return;
  if (i1 < 0 || i1 >= maxElements) {
    runtimeError("Invalid array index");
    return;
  }
  int index = findVariable(name);
  if (index >= 0 && variables[index].numDims > 1) {
    runtimeError("Invalid array rank");
    return;
  }
  if (index < 0 || i1 >= variables[index].totalSize) {
    const int size = i1 < 10 ? 10 : i1 + 1;
    if (!resizeArray(name, 1, &size, true)) return;
    index = findVariable(name);
  }
  if (validVariableIndex(index)) variables[index].arrayData[i1] = value;
}

static void writeArray(const String& name, int rank, const int* coords, double value) {
  if (runtimeFailed) return;
  int index = findVariable(name);
  int offset = offsetOf(index, rank, coords);
  if (offset < 0) {
    runtimeError("Invalid array index or rank");
    return;
  }
  variables[index].arrayData[offset] = value;
}

void setArrayValue2D(String name, int i1, int i2, double value) {
  const int coords[] = {i1, i2};
  writeArray(name, 2, coords, value);
}

void setArrayValue3D(String name, int i1, int i2, int i3, double value) {
  const int coords[] = {i1, i2, i3};
  writeArray(name, 3, coords, value);
}
