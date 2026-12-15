@echo off
REM Optional command-line build (Visual Studio Developer Command Prompt). Otherwise open Articulus.sln.
msbuild Articulus.sln /p:Configuration=Release /p:Platform=Win32 /m
if errorlevel 1 exit /b 1
bin\Release\UnitTests.exe
echo.
echo Run bin\Release\Problem1.exe or bin\Release\Problem2.exe
