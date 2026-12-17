#include "Auth.h"
#ifdef YAZEKA_AUTH
#include <cstdio>
#include <cstring>
#include "Program.h"
#include "Transfer.h"
#ifdef ARDUINO_ARCH_ESP32
#include "LocalAuthKey.h"
#include <bootloader_random.h>
#include <esp_system.h>
#include <mbedtls/md.h>
#else
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#pragma comment(lib,"bcrypt.lib")
// Fixed public fixture only in the Windows simulator.
static constexpr unsigned char deviceKey[32] = {1};
#endif

namespace {
static_assert(sizeof(deviceKey)==32,"Expected a 256-bit device key");
char nonce[33];
uint32_t sequence, activity, failureTime;
unsigned failures;
bool pending, loggedIn;

bool challenge() {
  unsigned char bytes[16];
#ifdef ARDUINO_ARCH_ESP32
  // This standalone firmware uses neither the ADC nor RF during login.
  bootloader_random_enable();
  esp_fill_random(bytes,sizeof(bytes));
  bootloader_random_disable();
#else
  if (BCryptGenRandom(nullptr,bytes,sizeof(bytes),BCRYPT_USE_SYSTEM_PREFERRED_RNG)!=0)
    return false;
#endif
  for (int i=0;i<16;++i) std::snprintf(nonce+2*i,3,"%02x",unsigned(bytes[i]));
  return true;
}

bool check(const String& line) {
  // !SSSSSSSS <64 lowercase hex chars> <payload>
  if (line.length()<=75 || line.charAt(0)!='!' ||
      line.charAt(9)!=' ' || line.charAt(74)!=' ') return false;
  char counter[9];
  std::snprintf(counter,sizeof(counter),"%08lx",(unsigned long)sequence);
  if (std::memcmp(counter,line.c_str()+1,8)) return false;
  unsigned char msg[40+MAX_INPUT_LENGTH+10];
  size_t size = line.length()-75;
  if (size>sizeof(msg)-40) return false;
  std::memcpy(msg,nonce,32);
  std::memcpy(msg+32,counter,8);
  std::memcpy(msg+40,line.c_str()+75,size);
  unsigned char mac[32];
#ifdef ARDUINO_ARCH_ESP32
  auto md = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
  if (!md || mbedtls_md_hmac(md,deviceKey,sizeof(deviceKey),msg,40+size,mac)!=0)
    return false;
#else
  BCRYPT_ALG_HANDLE alg;
  if (BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,BCRYPT_ALG_HANDLE_HMAC_FLAG)!=0)
    return false;
  auto status = BCryptHash(alg,const_cast<PUCHAR>(deviceKey),32,msg,ULONG(40+size),mac,32);
  BCryptCloseAlgorithmProvider(alg,0);
  if (status!=0) return false;
#endif
  const char hex[]="0123456789abcdef";
  volatile unsigned difference = 0;
  for (int i=0;i<32;++i) {
    difference |= line.charAt(10+2*i)^hex[mac[i]>>4];
    difference |= line.charAt(11+2*i)^hex[mac[i]&15];
  }
  return difference==0;
}

void lock() {
  loggedIn = pending = false;
  sequence = 0;
  if (uploading()) transferCommand("UPLOAD ABORT");
}
}

void expireAuthentication() {
  uint32_t now = millis();
  if ((loggedIn || pending) && uint32_t(now-activity) >= (pending ? 30000u : 300000u))
    lock();
}

bool authorizeInput(String& line) {
  expireAuthentication();
  uint32_t now = millis();
  if (line.equalsIgnoreCase("AUTH STATUS")) {
    Serial.println(loggedIn ? "AUTH ON ADMIN" : "AUTH ON LOCKED");
    return false;
  }
  if (failures && uint32_t(now-failureTime)<(250u << failures)) {
    Serial.println("AUTH WAIT");
    return false;
  }
  if (line.equalsIgnoreCase("LOGIN")) {
    lock();
    pending = challenge();
    activity = now;
    if (pending) {
      Serial.print("CHALLENGE ");
      Serial.println(nonce);
    } else Serial.println("AUTH ERROR");
    return false;
  }
  if (!(pending || loggedIn) || !check(line) || sequence==UINT32_MAX) {
    if (pending || loggedIn) {
      failureTime = now;
      if (failures<5) ++failures;
      lock();
    }
    Serial.println("AUTH REQUIRED");
    return false;
  }
  ++sequence;
  activity = now;
  size_t length = line.length()-75;
  line = line.substring(75);
  if (line.length()!=length) {
    lock();
    Serial.println("AUTH ERROR");
    return false;
  }
  if (pending) {
    if (line!="ADMIN") {
      lock();
      Serial.println("AUTH REQUIRED");
      return false;
    }
    pending = false;
    loggedIn = true;
    failures = 0;
    Serial.println("AUTH OK");
    return false;
  }
  if (line.equalsIgnoreCase("LOCK") || line.equalsIgnoreCase("LOGOUT")) {
    lock();
    Serial.println("LOCKED");
    return false;
  }
  return true;
}
#endif
