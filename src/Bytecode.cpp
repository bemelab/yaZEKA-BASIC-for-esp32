#include "Program.h"
#include "Commands.h"
#include <new>
#include <climits>
#include "Execution.h"

// Pass one sizes the instruction stream. Pass two fills it before the editor
// commits the line. No evaluation or variable creation occurs during editing.
static bool encode(const String& source, int start, int limit, bool branch,
                   Instruction* output, uint16_t& used) {
  while (start < limit) {
    while (start < limit && isspace(source.charAt(start))) ++start;
    if (start >= limit) break;
    int end = statementEnd(source, start, limit);
    if (start == end) { ++start; continue; }
    int word = start;
    while (word < end && source.charAt(word) != ' ') ++word;
    String keyword = source.substring(start,word);
    if (keyword.length() != size_t(word-start)) return false;
    keyword.toUpperCase();
    uint8_t op = lookupCommand(keyword);
    if (branch && isDigit(source.charAt(start))) op = CMD_GOTO;
    const int arg = branch && isDigit(source.charAt(start)) ? start :
                    (word < end ? word+1 : end);
    int thenAt = 0, elseAt = 0;
    if (op == CMD_IF && !branch) {
      end = limit;
      int thenPos = findKeyword(source,"THEN",arg);
      if (thenPos >= 0) {
        thenAt = thenPos;
        int alt = findKeyword(source,"ELSE",thenAt+4);
        if (alt >= 0) elseAt = alt;
      }
    }
    if (output) {
      Instruction& ins = output[used];
      ins = {uint16_t(start), uint16_t(end), uint16_t(arg), uint16_t(limit),
             uint16_t(thenAt), uint16_t(elseAt),op,branch,{}};
      int begin = op == CMD_UNKNOWN ? start : arg;
      int stop = thenAt ? thenAt : end;
      if (thenAt) {
        int first = thenAt+4;
        const int yesEnd = elseAt ? elseAt : end;
        while (first < yesEnd && isspace(source.charAt(first))) ++first;
        if (first == yesEnd) stop = begin;
      }
      while (begin < stop && isspace(source.charAt(begin))) ++begin;
      while (stop > begin && isspace(source.charAt(stop-1))) --stop;
      if (op != CMD_REM && stop > begin) {
        ins.operand = source.substring(begin,stop);
        if (ins.operand.length() != size_t(stop-begin)) return false;
        if (op == CMD_NEXT) ins.operand.toUpperCase();
      }
    }
    ++used;
    if (thenAt) {
      if (!encode(source,thenAt+4,elseAt ? elseAt : limit,true,output,used)) return false;
      if (elseAt && !encode(source,elseAt+4,limit,true,output,used)) return false;
    }
    start = end + 1;
  }
  return true;
}

bool SourceLine::compile() {
  String source = text;
  if (source != text) return false;
  stripComments(source);
  length = source.length();
  uint16_t size = 0;
  if (!encode(source,0,length,false,nullptr,size)) return false;
  if (!size) return true;
  code.reset(new (std::nothrow) Instruction[size]);
  return code && encode(source,0,length,false,code.get(),count) && count == size;
}

// Link without evaluating unreachable statements. Bad targets still raise
// their original diagnostics only when reached. RUN also handles edited lines.
void linkProgram() {
  for (int row = 0; row < programSize; ++row) {
    const auto& source = listing[row];
    for (int i = 0; i < source.count; ++i) {
      auto& ins = source.code[i];
      if (ins.op != CMD_GOTO && ins.op != CMD_GOSUB) continue;
      ins.thenAt = 0;
      int number = 0;
      for (size_t pos=0; pos<ins.operand.length(); ++pos) {
        const char c = ins.operand.charAt(pos);
        if (c<'0' || c>'9' || number > (INT_MAX-(c-'0'))/10) { number = 0; break; }
        number = number*10 + (c-'0');
      }
      if (number) ins.thenAt = findLineIndex(number)+1;
    }
  }
}

void executeBytecode(int start, int limit, bool branch) {
  const auto& row = listing[pc];
  for (unsigned i = 0; i < row.count && programState == RUNNING && !jumped; ++i) {
    const Instruction& ins = row.code[i];
    if (ins.start >= limit) break;
    if (ins.start < start || ins.branch != branch) continue;
    if (branch && ins.op == CMD_IF) {
      runtimeError("Nested IF requires a separate line");
      return;
    }
    const int next = ins.end+1;
    afterStatement = {pc, next < int(ins.limit) ? next : -1, int(ins.limit), branch};
    if (ins.thenAt && (ins.op == CMD_GOTO || ins.op == CMD_GOSUB)) {
      const int destination = ins.thenAt-1;
      if (ins.op == CMD_GOSUB) callSubroutine(destination);
      else { pc = destination; jumped = true; }
      return;
    }
    dispatch(ins);
    if (ins.op == CMD_IF) return;
  }
}
