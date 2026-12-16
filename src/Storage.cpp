#include "Language.h"
#include <new>
#include <utility>
#include <cstring>
#ifdef ARDUINO_ARCH_ESP32
#include <nvs.h>
#else
#include <map>
#include <string>
#endif

namespace {
constexpr size_t capacity = 8192;
using Bytes = std::unique_ptr<uint8_t[]>;

bool transfer(bool save, const String& key, Bytes& data, size_t& length) {
#ifdef ARDUINO_ARCH_ESP32
  nvs_handle_t handle;
  if (nvs_open("yazeka_basic",save ? NVS_READWRITE : NVS_READONLY,&handle) != ESP_OK)
    return false;
  bool ok;
  if (save) {
    ok = nvs_set_blob(handle,key.c_str(),data.get(),length) == ESP_OK &&
         nvs_commit(handle) == ESP_OK;
  } else {
    ok = nvs_get_blob(handle,key.c_str(),nullptr,&length) == ESP_OK &&
         length >= 8 && length <= capacity;
    if (ok) {
      data.reset(new (std::nothrow) uint8_t[length]);
      ok = data && nvs_get_blob(handle,key.c_str(),data.get(),&length) == ESP_OK;
    }
  }
  nvs_close(handle);
  return ok;
#else
  static std::map<std::string,std::string> slots;
  if (save) slots[key].assign(reinterpret_cast<const char*>(data.get()),length);
  else {
    auto it = slots.find(key);
    if (it == slots.end()) return false;
    length = it->second.size();
    data.reset(new uint8_t[length]);
    memcpy(data.get(),it->second.data(),length);
  }
  return true;
#endif
}

uint32_t checksum(const Bytes& data, size_t length) {
  uint32_t hash = 2166136261u;
  for (size_t i = 8; i < length; ++i) hash = (hash ^ data[i]) * 16777619u;
  return hash;
}

// YZB1, checksum, then little-endian 32-bit line and 16-bit byte count per record.
bool unpack(const Bytes& data, size_t length, Listing& staged) {
  if (length < 8 || memcmp(data.get(),"YZB1",4)) return false;
  uint32_t expected;
  memcpy(&expected,data.get()+4,4);
  if (expected != checksum(data,length)) return false;
  int previous = 0;
  for (size_t pos = 8; pos < length;) {
    if (length-pos < 6) return false;
    int32_t number;
    uint16_t size;
    memcpy(&number,data.get()+pos,4);
    memcpy(&size,data.get()+pos+4,2);
    pos += 6;
    if (number <= previous || !size || size > MAX_INPUT_LENGTH || size > length-pos) return false;
    String text;
    if (!text.reserve(size)) return false;
    for (int j = 0; j < size; ++j) {
      char c = data[pos++];
      if (!c || c == '\r' || c == '\n') return false;
      text += c;
    }
    if (text.length() != size || !staged.put(number,std::move(text))) return false;
    previous = number;
  }
  return true;
}
}

void storageCommand(bool save, const String& slot) {
  String key = slot;
  if (key.length() != slot.length()) return runtimeError("Out of memory");
  if (!slot.length()) key = "MAIN";
  else if (key.length() >= 2 && key.charAt(0) == '"' && key.endsWith("\""))
    key = key.substring(1,key.length()-1);
  if (!key.length() || key.length() > 15) return runtimeError("Invalid slot name");
  for (size_t i = 0; i < key.length(); ++i)
    if (!isalnum((unsigned char)key.charAt(i)) && key.charAt(i) != '_')
      return runtimeError("Invalid slot name");
  key.toUpperCase();
  Bytes data;
  size_t length = 8;
  if (save) {
    for (int i = 0; i < programSize; ++i) length += 6 + programLines[i].length();
    if (length > capacity) return runtimeError("Program exceeds slot limit");
    data.reset(new (std::nothrow) uint8_t[length]);
    if (!data) return runtimeError("Out of memory");
    memcpy(data.get(),"YZB1",4);
    size_t pos = 8;
    for (int i = 0; i < programSize; ++i) {
      int32_t number = lineNumbers[i];
      uint16_t size = programLines[i].length();
      memcpy(data.get()+pos,&number,4);
      memcpy(data.get()+pos+4,&size,2);
      memcpy(data.get()+pos+6,programLines[i].c_str(),size);
      pos += 6+size;
    }
    uint32_t hash = checksum(data,length);
    memcpy(data.get()+4,&hash,4);
  }
  if (!transfer(save,key,data,length)) return runtimeError(save ? "SAVE failed" : "LOAD failed");
  if (!save) {
    Listing staged;
    if (!unpack(data,length,staged)) return runtimeError("Invalid or unreadable program");
    listing.exchange(staged);
    clearRuntime();
  }
  Serial.println("OK");
}
