@echo off
setlocal
echo ============================================================
echo   Building Native C++ Background Engine with MinGW G++
echo ============================================================

set COMPILER=C:\MinGW\bin\g++.exe
if not exist "%COMPILER%" (
    echo [ERROR] MinGW g++ not found at %COMPILER%
    exit /b 1
)

cd /d "%~dp0"

echo Compiling C++ modules...
"%COMPILER%" -std=c++11 -O2 -Wall ^
    main.cpp ^
    desktop_manager.cpp ^
    hook_engine.cpp ^
    tray_service.cpp ^
    ipc_server.cpp ^
    -o cpp_background_engine.exe ^
    -mwindows ^
    -luser32 -lgdi32 -lshell32 -lws2_32 ^
    -static-libgcc -static-libstdc++

if %ERRORLEVEL% NEQ 0 (
    echo.
    echo [BUILD FAILED] An error occurred during C++ compilation.
    exit /b %ERRORLEVEL%
)

echo.
echo ============================================================
echo   [SUCCESS] cpp_background_engine.exe built successfully!
echo   Location: %~dp0cpp_background_engine.exe
echo ============================================================
endlocal
