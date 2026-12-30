// Minimal Arduino API for the MSVC host tests only.
#pragma once
#include <cmath>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#define HEX 16
#define BIN 2
#define isAlpha isalpha
#define isDigit isdigit
#define isPrintable isprint
#define F(x) x
inline long testTimeOffset = 0;
inline long millis() { return clock() + testTimeOffset; }
inline unsigned esp_random() { return 123; }
inline unsigned seedCalls = 0;
inline void randomSeed(unsigned n) { ++seedCalls; srand(n); }
inline int random(int n) { return rand() % n; }
// One-shot fault injection for checked Arduino String::reserve calls.
inline size_t failReserveLength = 0;
struct String : std::string {
  bool reserve(size_t n) {
    if (n && n == failReserveLength) {
      failReserveLength = 0;
      return false;
    }
    std::string::reserve(n);
    return true;
  }
  using std::string::string;
  String() = default;
  String(const std::string &x) : std::string(x) {}
  String(char x) : std::string(1, x) {}
  explicit String(int i, int base = 10) {
    char buf[64];
    _itoa_s(i, buf, 64, base);
    assign(buf);
  }
  explicit String(double x, int p = 2) {
    std::ostringstream o;
    o << std::fixed << std::setprecision(p) << x;
    assign(o.str());
  }
  char charAt(size_t i) const { return i < size() ? at(i) : 0; }
  bool startsWith(const String &x) const { return find(x) == 0; }
  bool endsWith(const String &x) const {
    return size() >= x.size() && compare(size() - x.size(), x.size(), x) == 0;
  }
  bool equalsIgnoreCase(const String &x) const {
    return !_stricmp(c_str(), x.c_str());
  }
  template <class T> int indexOf(T x, int i = 0) const {
    return int(find(x, i));
  }
  int lastIndexOf(char x) const { return int(rfind(x)); }
  inline static size_t substringCalls = 0;
  String substring(size_t a, size_t b = npos) const {
    ++substringCalls;
    return a >= size() ? String() : String(substr(a, b - a));
  }
  void trim() {
    erase(0, find_first_not_of(" \t\r\n"));
    erase(find_last_not_of(" \t\r\n") + 1);
  }
  inline static size_t uppercaseCalls = 0;
  void toUpperCase() {
    ++uppercaseCalls;
    for (auto &c : *this)
      c = toupper(c);
  }
  void toLowerCase() {
    for (auto &c : *this)
      c = tolower(c);
  }
  void remove(size_t i) { erase(i); }
  void replace(String a, String b) {
    size_t i = 0;
    while ((i = find(a, i)) != npos) {
      std::string::replace(i, a.size(), b);
      i += b.size();
    }
  }
  inline static int literalReads = 0;
  double toDouble() const { ++literalReads; return atof(c_str()); }
  int toInt() const { return atoi(c_str()); }
};
inline struct Port {
  void begin(int) {}
  operator bool() { return true; }
  std::string incoming;
  int available() { return (int)incoming.size(); }
  char read() {
    char c = incoming.front();
    incoming.erase(0, 1);
    return c;
  }
  template <class T> void print(T x) { std::cout << x; }
  void print(double x, int p) {
    // Match the Arduino-ESP32 Print::printFloat range guard.
    if (std::fabs(x) > 4294967040.0) {
      std::cout << "ovf";
      return;
    }
    std::cout << std::fixed << std::setprecision(p) << x;
  }
  template <class... T> void println(T... x) {
    if constexpr (sizeof...(x))
      print(x...);
    std::cout << std::endl;
  }
} Serial;
