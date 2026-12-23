@echo off
echo Compiling Genius SSD Lab (Windows Native C + Win32 GUI)...
gcc -O2 -Wall -municode -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0601 ^
  core/genius_core.c gui/windows_gui.c ^
  -o GeniusSSDLab-Windows-x64.exe ^
  -lgdi32 -lcomctl32 -lole32 -lrpcrt4 -mwindows
if %errorlevel% neq 0 (
  echo Build failed. Make sure MinGW-w64 gcc is installed and on PATH.
  pause
  exit /b 1
)
echo SUCCESS: GeniusSSDLab-Windows-x64.exe
pause
