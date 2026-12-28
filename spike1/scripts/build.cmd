@echo off
REM ============================================================================
REM SCUWPP Spike 1 - native build (MSVC, store mode)
REM Requires: VS 2022+ "x64 Native Tools Command Prompt" (INCLUDE/LIB set by
REM vcvarsall), Windows SDK 10.0.26100.0 or 10.0.22621.0.
REM Usage (from spike1\): scripts\build.cmd
REM ============================================================================
setlocal
cd /d "%~dp0.."

where cl >nul 2>&1
if errorlevel 1 (
  echo [build] cl.exe not on PATH - run from a VS x64 Native Tools prompt, or
  echo [build] call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat" x64
  exit /b 1
)

if not exist build mkdir build

echo [build] compiling...
cl /nologo /c /std:c++17 /EHsc /ZW /APPCONTAINER ^
  /D_WIN32_WINNT=0x0A00 /D_UNICODE /DUNICODE /W3 ^
  /Fo:build\ src\App.cpp src\Logger.cpp src\JvmHost.cpp
if errorlevel 1 exit /b 1

echo [build] linking SCUWPP.exe...
link /nologo /APPCONTAINER /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup ^
  /OUT:build\SCUWPP.exe ^
  build\App.obj build\Logger.obj build\JvmHost.obj ^
  windowsapp.lib ws2_32.lib
if errorlevel 1 exit /b 1

echo [build] done: build\SCUWPP.exe
endlocal
