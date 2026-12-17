#include "Program.h"
#include "Precompile.h"
#include <new>
#include <utility>

Listing listing;
int& programSize = listing.count;
const TextView programLines{};
const NumberView lineNumbers{};

const SourceLine& Listing::operator[](int i) const {
  static const SourceLine empty;
  if (i < 0 || i >= count) return empty;
  return pages[i/width][i%width];
}

int Listing::lower(int number) const {
  int lo = 0, hi = count;
  while (lo < hi) {
    const int mid = lo + (hi - lo) / 2;
    if ((*this)[mid].number < number) lo = mid + 1;
    else hi = mid;
  }
  return lo;
}

void Listing::erase(int first, int last) {
  const int begin = lower(first);
  int end = begin;
  while (end < count && item(end).number <= last) ++end;
  if (begin == end) return;
  const int old = count;
  count -= end - begin;
  for (int i = begin; i < count; ++i) item(i) = std::move(item(i + end - begin));
  for (int i = count; i < old; ++i) {
    releaseText(item(i).text);
    item(i).code.reset();
  }
  for (int i = (count+width-1)/width; i*width < old; ++i) pages[i].reset();
}

bool Listing::put(int number, String&& text) {
  if (!text.length()) {
    erase(number,number);
    return true;
  }
  const int at = lower(number);
  const bool insert = at == count || item(at).number != number;
  if (insert && count >= MAX_PROGRAM_LINES) {
    runtimeError("Program memory full!");
    return false;
  }
  SourceLine staged;
  staged.number = number;
  staged.text = std::move(text);
  if (!staged.compile()) {
    runtimeError("Out of memory");
    return false;
  }
  if (insert) {
    if (count % width == 0) {
      pages[count/width].reset(new (std::nothrow) SourceLine[width]);
      if (!pages[count/width]) {
        runtimeError("Out of memory");
        return false;
      }
    }
    for (int i = count; i > at; --i) item(i) = std::move(item(i-1));
    ++count;
  }
  item(at) = std::move(staged);
  if (this == &listing) precompileLine(item(at));
  return true;
}

void Listing::exchange(Listing& other) {
  for (size_t i = 0; i < sizeof(pages)/sizeof(pages[0]); ++i) pages[i].swap(other.pages[i]);
  std::swap(count,other.count);
  if (this == &listing || &other == &listing) {
    resetPrecompiled();
    for (int i=0; i<listing.count; ++i) precompileLine(listing[i]);
  }
}

void Listing::reset() {
  if (this == &listing) resetPrecompiled();
  for (auto& page : pages) page.reset();
  count = 0;
}
