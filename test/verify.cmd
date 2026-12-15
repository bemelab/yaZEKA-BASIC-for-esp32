@echo off
setlocal
cd /d "%~dp0.." || exit /b 1
echo Verifying working tree based on
git rev-parse --short HEAD || exit /b 1
git status --short
where cl.exe >nul 2>nul
if errorlevel 1 call :setup_msvc
if not "%errorlevel%"=="0" exit /b 1
cd /d "%~dp0.." || exit /b 1
call test\host\run.cmd
if not "%errorlevel%"=="0" exit /b 1
echo Host tests passed. Building esp32dev.
set "PIO_EXE=%USERPROFILE%\.platformio\penv\Scripts\pio.exe"
if not exist "%PIO_EXE%" set "PIO_EXE=pio.exe"
"%PIO_EXE%" run -e esp32dev -j 4
if not "%errorlevel%"=="0" exit /b 1
echo Verification passed. No board was accessed.
exit /b 0

:setup_msvc
set "FINDER=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%FINDER%" goto :no_msvc
set "TOOLS_DIR="
for /f "usebackq delims=" %%D in (`"%FINDER%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "TOOLS_DIR=%%D"
if not defined TOOLS_DIR goto :no_msvc
call "%TOOLS_DIR%\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo
if not "%errorlevel%"=="0" exit /b 1
exit /b 0

:no_msvc
echo Install MSVC x64 tools or run from a Visual Studio developer prompt. 1>&2
exit /b 1
