@echo off
REM Build the project on Windows with MinGW g++ (needs g++ in PATH)
REM -lws2_32 links the Windows sockets library that cpp-httplib needs
g++ -std=c++17 -D_WIN32_WINNT=0x0A00 main.cpp -o shop.exe -lws2_32
if errorlevel 1 (
  echo Build failed.
  pause
  exit /b 1
)
echo Build OK. Starting the program...
shop.exe
pause
