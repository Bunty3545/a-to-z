@echo off
setlocal
echo ============================================
echo  Building Native C Kiosk Launcher (kiosk_launcher.exe)
echo ============================================

where gcc >nul 2>nul
if %errorlevel% neq 0 (
    echo [ERROR] GCC compiler not found in PATH! Please ensure MinGW is installed.
    exit /b 1
)

echo [1/2] Compiling kiosk_launcher.c with GCC...
gcc -O2 kiosk_launcher.c -o kiosk_launcher.exe -luser32 -lkernel32
if %errorlevel% neq 0 (
    echo [ERROR] Compilation failed!
    exit /b %errorlevel%
)
echo Done.

echo [2/2] Running Self-Diagnostic Test...
kiosk_launcher.exe --test
if %errorlevel% neq 0 (
    echo [ERROR] Self-test failed!
    exit /b %errorlevel%
)

echo.
echo ============================================
echo  SUCCESS! Native Kiosk Launcher built:
echo  kiosk_launcher.exe
echo ============================================
pause
