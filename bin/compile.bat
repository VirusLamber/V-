@echo off
set PATH=%~dp0gcc\bin;%PATH%
echo Compiling vplus.exe with local g++...
g++ -std=c++17 -o "%~dp0vplus.exe" "%~dp0..\src\main.cpp" -I "%~dp0..\src"
if %errorlevel% equ 0 (
    echo Compilation successful!
) else (
    echo Compilation failed!
    echo Make sure you have copied all MinGW files including libexec folder
)
pause
