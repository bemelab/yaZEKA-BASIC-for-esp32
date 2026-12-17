#include "Transfer.h"
#include "Program.h"
#include <cstdio>
#include <climits>
#include <utility>

#ifdef YAZEKA_AUTH
bool terminalEcho = false;
#else
bool terminalEcho = true;
#endif

namespace {
Listing staged;
bool active, patching;
uint32_t expected, lastActivity;

struct Digest {
  uint32_t state = 0xffffffffu;
  unsigned bytes = 0;

  void add(const char* text) {
    while (*text) {
      state ^= static_cast<uint8_t>(*text++);
      for (int i = 0; i < 8; ++i)
        state = (state >> 1) ^ ((state & 1) ? 0xedb88320u : 0u);
      ++bytes;
    }
  }

  void line(const SourceLine& row) {
    char number[16];
    std::snprintf(number,sizeof(number),"%d ",row.number);
    add(number);
    add(row.text.c_str());
    add("\n");
  }

  void program(const Listing& source) {
    for (int i = 0; i < source.count; ++i) line(source[i]);
  }

  uint32_t crc() const { return ~state; }
  void print() const {
    char hex[9];
    std::snprintf(hex,sizeof(hex),"%08lX",(unsigned long)crc());
    Serial.println(hex);
  }
};

bool hexValue(const String& input, int start, uint32_t& value) {
  value = 0;
  for (int i = 0; i < 8; ++i) {
    int c = toupper((unsigned char)input.charAt(start+i));
    if (c >= '0' && c <= '9') c -= '0';
    else if (c >= 'A' && c <= 'F') c -= 'A'-10;
    else return false;
    value = (value << 4) | c;
  }
  return true;
}

void cancel() {
  active = patching = false;
  staged.reset();
}

void receive(const String& input) {
  uint32_t supplied;
  if (input.length() < (patching ? 11u : 13u) || input.length() > MAX_INPUT_LENGTH+10 ||
      input.charAt(0) != '@' || input.charAt(9) != ' ' || !hexValue(input,1,supplied))
  {
    Serial.println("NACK FRAME");
    return;
  }
  Digest digest;
  digest.add(input.c_str()+10);
  digest.add("\n");
  if (digest.crc() != supplied) {
    Serial.println("NACK CRC");
    return;
  }
  int n = 0, pos = 10;
  while (isDigit(input.charAt(pos))) {
    int digit = input.charAt(pos++)-'0';
    if (n > (INT_MAX-digit)/10) {
      Serial.println("NACK NUMBER");
      return;
    }
    n = n*10+digit;
  }
  if (patching && n && input.charAt(10)!='0' && pos==(int)input.length()) {
    staged.erase(n,n);
    Serial.print("ACK ");
    Serial.println(n);
    return;
  }
  if (!n || input.charAt(10)=='0' || input.charAt(pos)!=' ' ||
      ++pos >= (int)input.length() || isspace(input.charAt(pos)) ||
      isspace(input.charAt(input.length()-1))) {
    Serial.println("NACK FORMAT");
    return;
  }
  String text = input.substring(pos);
  if (text.length() != input.length()-pos) {
    Serial.println("NACK MEMORY");
    return;
  }
  // A retry after a lost ACK must not add a second record.
  if (!patching && staged.count && n <= staged[staged.count-1].number) {
    const auto& last = staged[staged.count-1];
    if (n != last.number || last.text != text) {
      Serial.println("NACK ORDER");
      return;
    }
  } else if (!staged.put(n,std::move(text))) {
    Serial.println("NACK STORE");
    return;
  }
  Serial.print("ACK ");
  Serial.println(n);
}

void session(const String& input) {
  lastActivity = millis();
  if (input.equalsIgnoreCase("UPLOAD ABORT") || input.equalsIgnoreCase("BREAK")) {
    cancel();
    Serial.println("ABORTED");
  } else if (input.equalsIgnoreCase("UPLOAD END")) {
    Digest complete;
    complete.program(staged);
    if (!staged.count || complete.crc() != expected) {
      cancel();
      Serial.println("NACK PROGRAM");
      return;
    }
    listing.exchange(staged);
    cancel();
    clearRuntime();
    Serial.print("VERIFIED ");
    complete.print();
  } else receive(input);
}
}

bool uploading() { return active; }

void expireTransfer() {
  if (active && uint32_t(millis()-lastActivity) >= 30000u) {
    cancel();
    Serial.println("NACK TIMEOUT");
    Serial.println("Ready.");
  }
}

bool transferCommand(const String& input) {
  if (active) {
    session(input);
    return true;
  }
  if (input.charAt(0)=='@') {
    Serial.println("NACK IDLE");
    return true;
  }
  int space = input.indexOf(' ');
  String cmd = input.substring(0,space < 0 ? input.length() : space);
  cmd.toUpperCase();
  if (cmd!="ECHO" && cmd!="INFO" && cmd!="SIZE" && cmd!="CRC32" &&
      cmd!="VERIFY" && cmd!="UPLOAD") return false;
  if (programState != IDLE) {
    Serial.println("BUSY");
    return true;
  }
  String arg;
  if (space >= 0) {
    arg = input.substring(space+1);
    if (arg.length() != input.length()-space-1) {
      runtimeError("Out of memory");
      return true;
    }
    arg.trim();
    arg.toUpperCase();
  }
  uint32_t target;
  if (cmd=="ECHO") {
#ifdef YAZEKA_AUTH
    if (arg=="ON") {
      Serial.println("ECHO OFF");
      return true;
    }
#endif
    if (arg=="ON" || arg=="OFF") terminalEcho = arg=="ON";
    else if (arg.length()) {
      Serial.println("Expected ECHO ON or OFF");
      return true;
    }
    Serial.println(terminalEcho ? "ECHO ON" : "ECHO OFF");
  } else if (cmd=="INFO" && !arg.length()) {
    Serial.print("yaZEKA BASIC " YAZEKA_VERSION " PROTOCOL 1 MAXLINES ");
    Serial.print(MAX_PROGRAM_LINES);
    Serial.print(" MAXINPUT ");
    Serial.print(MAX_INPUT_LENGTH);
    Serial.println(" PATCH");
  } else if (cmd=="UPLOAD") {
    if (arg.length()==23 && arg.startsWith("PATCH ") && arg.charAt(14)==' ' &&
        hexValue(arg,6,target) && hexValue(arg,15,expected)) {
      Digest original;
      original.program(listing);
      if (original.crc()!=target) {
        Serial.println("NACK BASE");
        return true;
      }
      for (int i=0; i<programSize; ++i) {
        String copy = programLines[i];
        if (copy.length()!=programLines[i].length() ||
            !staged.put(lineNumbers[i],std::move(copy))) {
          cancel();
          Serial.println("NACK STORE");
          return true;
        }
      }
      active = patching = true;
      lastActivity = millis();
      Serial.println("PATCH READY");
    } else if (arg.length()==14 && arg.startsWith("BEGIN ") && hexValue(arg,6,target)) {
      active = true;
      expected = target;
      lastActivity = millis();
      Serial.println("UPLOAD READY");
    } else Serial.println("NACK IDLE");
  } else if (cmd=="CRC32" || (cmd=="SIZE" && !arg.length()) || cmd=="VERIFY") {
    Digest d;
    if (cmd=="CRC32" && arg.length()) {
      int i = findLineIndex(parseLineNumber(arg));
      if (i < 0) {
        runtimeError("Undefined line");
        return true;
      }
      d.line(listing[i]);
    } else d.program(listing);
    if (cmd=="SIZE") {
      Serial.print("LINES ");
      Serial.print(programSize);
      Serial.print(" BYTES ");
      Serial.println(d.bytes);
    } else if (cmd=="VERIFY") {
      if (arg.length()!=8 || !hexValue(arg,0,target)) {
        runtimeError("Expected 8 hex digits");
        return true;
      }
      Serial.print(d.crc()==target ? "VERIFIED " : "MISMATCH ");
      d.print();
    } else {
      Serial.print("CRC32 ");
      d.print();
    }
  } else runtimeError("Unexpected command argument");
  return true;
}
