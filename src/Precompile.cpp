#include "Precompile.h"
#include "Commands.h"
#include "Calculator.h"
#include <cstring>
#include <new>

namespace {
// Optional program-local cache. Each record is two byte lengths, the exact
// expression, and a null-terminated postfix string. Never store variable slots.
constexpr size_t capacity = 1536;
std::unique_ptr<char[]> bank;
size_t used;

const char* lookup(const String& expr) {
  for (size_t at=0; at<used;) {
    const size_t key = static_cast<unsigned char>(bank[at]);
    const size_t size = static_cast<unsigned char>(bank[at+1]);
    const char* text = bank.get()+at+2;
    if (expr.length()==key && !std::memcmp(text,expr.c_str(),key)) return text+key;
    at += key+size+3;
  }
  return nullptr;
}

void prepare(const String& source, int begin, int end) {
  if (end<=begin || end-begin>64 || used+8>capacity) return;
  String expr = source.substring(begin,end);
  if (expr.length()!=size_t(end-begin) || lookup(expr)) return;
  // A user-defined function may shadow an array after the line was entered.
  for (int i=0; i<end-begin; ++i) {
    const char c = expr.charAt(i);
    if (c=='$' || c=='"' || ((c=='F'||c=='f') &&
        (expr.charAt(i+1)=='N'||expr.charAt(i+1)=='n'))) return;
  }
  String postfix = calculator.toPostfix(expr,nullptr,true);
  const size_t bytes = expr.length()+postfix.length()+3;
  if (!postfix.length() || postfix.length()>255 || used+bytes>capacity) return;
  if (!bank) bank.reset(new (std::nothrow) char[capacity]);
  if (!bank) return;
  char* out = bank.get()+used;
  out[0] = static_cast<char>(expr.length());
  out[1] = static_cast<char>(postfix.length());
  std::memcpy(out+2,expr.c_str(),expr.length());
  std::memcpy(out+2+expr.length(),postfix.c_str(),postfix.length()+1);
  used += bytes;
}
}

void resetPrecompiled() {
  bank.reset();
  used = 0;
}

bool precompiledPostfix(const String& expr, String& postfix) {
  const char* hit = lookup(expr);
  if (!hit) return false;
  postfix = hit;
  return postfix.length()==std::strlen(hit);
}

void precompileLine(const SourceLine& row) {
  const String& text = row.text;
  for (int i=0; i<row.count && used+8<=capacity; ++i) {
    const auto& ins = row.code[i];
    int start = ins.argument, end = ins.end;
    if (ins.op==CMD_IF && ins.thenAt) end = ins.thenAt;
    else if (ins.op==CMD_UNKNOWN || ins.op==CMD_LET) {
      if (ins.op==CMD_UNKNOWN) start = ins.start;
      int eq = text.indexOf('=',start);
      if (eq<start || eq>=end) continue;
      int open = text.indexOf('(',start);
      if (open>start && open<eq && text.charAt(eq-1)==')') prepare(text,open+1,eq-1);
      start = eq+1;
    } else if (ins.op==CMD_FOR) {
      int eq = text.indexOf('=',start);
      if (eq<start || eq>=end) continue;
      int to = findKeyword(text,"TO",eq+1);
      if (to<0 || to>=end) continue;
      int step = findKeyword(text,"STEP",to+2);
      prepare(text,eq+1,to);
      prepare(text,to+2,step>=0 && step<end ? step : end);
      if (step>=0 && step<end) prepare(text,step+4,end);
      continue;
    } else if (ins.op!=CMD_WHILE) continue;
    while (start<end && isspace(text.charAt(start))) ++start;
    while (end>start && isspace(text.charAt(end-1))) --end;
    prepare(text,start,end);
  }
}
