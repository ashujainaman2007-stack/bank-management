@echo off
title Bank Management System
color 0A

echo ================================================
echo    BANK MANAGEMENT SYSTEM - AUTO SETUP
echo ================================================
echo.

:: ── Step 1: Check if g++ is installed ──
where g++ >nul 2>&1
if %errorlevel% neq 0 (
    echo [ERROR] g++ compiler not found!
    echo.
    echo Please install MinGW-w64 from:
    echo https://www.mingw-w64.org/downloads/
    echo.
    echo After installing, add MinGW bin folder to PATH:
    echo Example: C:\mingw64\bin
    echo.
    pause
    exit /b 1
)

echo [OK] g++ compiler found.
echo.

:: ── Step 2: Check if source file exists ──
if not exist "bank_management.cpp" (
    echo [ERROR] bank_management.cpp not found!
    echo Make sure this .bat file is in the SAME folder as bank_management.cpp
    echo.
    pause
    exit /b 1
)

echo [OK] Source file found.
echo.

:: ── Step 3: Compile ──
echo [INFO] Compiling... please wait.
echo.
g++ -std=c++17 -O2 -o bank.exe bank_management.cpp

if %errorlevel% neq 0 (
    echo.
    echo [ERROR] Compilation failed. See errors above.
    pause
    exit /b 1
)

echo [SUCCESS] Compiled successfully! (bank.exe created)
echo.
echo ================================================
echo    STARTING THE APPLICATION...
echo ================================================
echo.
timeout /t 2 /nobreak >nul

:: ── Step 4: Run ──
bank.exe

echo.
echo ================================================
echo    Program exited. Press any key to close.
echo ================================================
pause >nul
