@echo off
setlocal
cd /d "%~dp0\..\.."
if not exist .pio\host-tests mkdir .pio\host-tests
cl /nologo /O2 /EHsc /std:c++17 /Itest\host /Iinclude /Fo.pio\host-tests\ /Fe.pio\host-tests\memory.exe test\host\language.cpp test\host\stacks.cpp test\host\review3.cpp test\host\review4.cpp test\host\stress.cpp test\host\memory.cpp test\host\math_checks.cpp test\host\string_checks.cpp test\host\input_checks.cpp test\host\program_checks.cpp test\host\control_checks.cpp src\*.cpp
if not "%errorlevel%"=="0" exit /b 1
.pio\host-tests\memory.exe
if not "%errorlevel%"=="0" exit /b 1
exit /b 0
