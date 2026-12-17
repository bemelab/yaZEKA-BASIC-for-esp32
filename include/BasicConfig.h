#pragma once

#include <Arduino.h>

// ================================================================================
// yaZEKA BASIC INTERPRETER v1.21
// "Your Advanced Zero-Error Kernel Architecture"

// ================================================================================
// Version 1.19 - String variables and CPC string functions
// Version 1.18 - Tokenized postfix evaluation, CR/LF line input, optimized IF
// Version 1.17 - Variable index caching for faster variable access
// Version 1.16 - Simple command token lookup (switch instead of if-else)
// Version 1.14 - Expression caching, MILLIS
// ================================================================================

#define YAZEKA_VERSION "1.21"

// Keep the interpreter's frequently executed paths in ESP32 instruction RAM.
#ifdef ARDUINO_ARCH_ESP32
#define BASIC_HOT IRAM_ATTR
#else
#define BASIC_HOT
#endif

// --- Configuration ---
#define STACK_SIZE 100
#define MAX_INPUT_LENGTH 512
#define MAX_STRING_LEN 255
#define MAX_STRING_DEPTH 6
#define MAX_PROGRAM_LINES 1000
#define MAX_LOOP_DEPTH 32
#define MAX_GOSUB_DEPTH 32

// --- Constants ---
#define PI_CONST 3.141592653589793
#define E_CONST  2.718281828459045
