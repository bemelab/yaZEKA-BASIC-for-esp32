@echo off
setlocal
cd /d "%~dp0..\.."
if not exist .pio\bench mkdir .pio\bench
set "opts=/nologo /O2 /EHsc /std:c++17 /Itest\host /Iinclude /Fo.pio\bench\"
cl %opts% /Fe.pio\bench\time.exe test\benchmark\driver.cpp src\*.cpp || exit /b 1
cl %opts% /DYAZEKA_PROFILE /Fe.pio\bench\profile.exe test\benchmark\driver.cpp src\*.cpp || exit /b 1
