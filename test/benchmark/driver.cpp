// Build twice. Only the profiling binary times individual lines and tracks heap.
#include "Program.h"
#include "Console.h"
#include "Execution.h"
#include <chrono>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <new>
#include <cstddef>
#include <algorithm>

using Clock = std::chrono::steady_clock;
using Integer = unsigned long long;
static size_t live, peak, allocations;
#ifdef YAZEKA_PROFILE
extern Integer profileSlots, profileMisses, profileDynamic, profileFallback;

struct alignas(std::max_align_t) Header { size_t bytes; };
void* operator new(size_t n) {
  if (n > SIZE_MAX-sizeof(Header)) throw std::bad_alloc();
  auto h = static_cast<Header*>(std::malloc(sizeof(Header)+n));
  if (!h) throw std::bad_alloc();
  h->bytes = n;
  live += n;
  peak = std::max(peak,live);
  ++allocations;
  return h+1;
}
void operator delete(void* p) noexcept {
  if (!p) return;
  auto h = static_cast<Header*>(p)-1;
  live -= h->bytes;
  std::free(h);
}
void operator delete(void* p, size_t) noexcept { ::operator delete(p); }
void* operator new[](size_t n) { return ::operator new(n); }
void operator delete[](void* p) noexcept { ::operator delete(p); }
void operator delete[](void* p, size_t) noexcept { ::operator delete(p); }
#endif

static Integer elapsed(Clock::time_point since) {
  return std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-since).count();
}
static void require(bool condition) {
  if (!condition) { std::cerr << "Benchmark failed at pc " << pc << "\n"; std::exit(2); }
}

int main(int argc, char** argv) {
  require(argc == 5);
  std::ostringstream console;
  auto original = std::cout.rdbuf(console.rdbuf());
  std::ifstream file(argv[1]);
  std::string row;
  while (std::getline(file,row)) storeLine(row);
  int first = findLineIndex(atoi(argv[2])), last = findLineIndex(atoi(argv[3]));
  require(first >= 0 && last > first && !runtimeFailed);
  std::ostream report(original);
  std::string input;
  while (std::getline(std::cin,input)) {
    for (int trial=0; trial<atoi(argv[4]); ++trial) {
      clearRuntime();
      for (int warm=0; warm<=1; ++warm) {
        console.str("");
        startProgram();
        int budget = 20000000;
        auto step = [&]() {
          require(--budget > 0 && programState == RUNNING);
          executeNextBasicLine();
          require(!runtimeFailed);
        };
        while (programState == RUNNING) step();
        require(programState == AWAIT_INPUT);
        processInput(input);
        while (pc != first) step();
        step(); // Execute BASIC's start timestamp before the measurement.
#ifdef YAZEKA_PROFILE
        Integer times[MAX_PROGRAM_LINES]{}, visits[MAX_PROGRAM_LINES]{};
        profileSlots = profileMisses = profileFallback = profileDynamic = 0;
        String::substringCalls = 0;
        allocations = 0;
        size_t baseline = peak = live;
#endif
        auto begin = Clock::now();
        while (pc != last) {
#ifdef YAZEKA_PROFILE
          int index = pc;
          require(index >= 0 && index < programSize);
          auto t = Clock::now();
#endif
          step();
#ifdef YAZEKA_PROFILE
          times[index] += elapsed(t);
          ++visits[index];
#endif
        }
        auto ns = elapsed(begin);
#ifdef YAZEKA_PROFILE
        size_t high = peak-baseline, calls = allocations;
        report << "P," << input << "," << warm << "," << profileSlots-profileMisses
               << "," << profileMisses << "," << profileDynamic << "," << profileFallback
               << "," << String::substringCalls << "," << high << "," << calls << "\n";
        for (int i=0;i<programSize;++i)
          if (visits[i]) report << "L," << input << "," << warm << "," << lineNumbers[i]
                                << "," << visits[i] << "," << times[i] << "\n";
#endif
        while (programState == RUNNING) step();
        require(programState == AWAIT_INPUT);
        std::istringstream result(console.str());
        std::string digits;
        while (std::getline(result,row))
          if (!row.empty() && row.find_first_not_of("0123456789")==std::string::npos)
            digits = row;
        require(!digits.empty());
        breakProgram();
        report << "T," << input << "," << warm << "," << ns << "," << digits << "\n";
      }
    }
  }
  std::cout.rdbuf(original);
}
