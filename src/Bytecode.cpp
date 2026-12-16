#include "Program.h"
#include "Commands.h"
#include <new>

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
    if (output) output[used] = {uint16_t(start), uint16_t(end), uint16_t(arg),
        uint16_t(limit), uint16_t(thenAt), uint16_t(elseAt),op,branch};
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
    afterStatement = {pc, next < ins.limit ? next : -1, ins.limit, branch};
    String line = row.text.substring(ins.start,ins.end);
    if (line.length() != size_t(ins.end-ins.start)) {
      runtimeError("Out of memory");
      return;
    }
    dispatch(ins, std::move(line));
    if (ins.op == CMD_IF) return;
  }
}
