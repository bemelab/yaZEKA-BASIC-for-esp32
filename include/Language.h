#pragma once
#include "Program.h"

extern int8_t doTop;
extern Continuation doStack[MAX_LOOP_DEPTH];
extern bool paused;
void resetLanguage();
void continueProgram();
void extendedStatement(const Instruction& ins, const String& args);
bool editorCommand(const String& command, const String& args);
void storageCommand(bool save, const String& slot);
void resetData(int row);
void readData(const String& names);
void resetFunctions();
void defineFunction(const String& definition);
bool definedFunction(const String& name);
double invokeFunction(const String& name, const String& text, int& cursor, int argumentEnd = -1);
double freeBytes();
