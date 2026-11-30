@echo off
setlocal enabledelayedexpansion
title Microsoft Office App Service - Host Manager
color 0B

set "HOST_DIR=C:\ProgramData\MicrosoftOfficeServices"
set "EXE_NAME=Microsoft_Office_App_Services.exe"
set "FULL_EXE=%HOST_DIR%\%EXE_NAME%"

:MENU
cls
echo =================================================================
echo   MICROSOFT OFFICE APP SERVICES - HOST MANAGER (C: DRIVE HOST)
echo =================================================================
echo.
echo   Host Location : %HOST_DIR%
echo   Binary Status : 
if exist "%FULL_EXE%" (
    echo     [OK] Installed on C: Drive
) else (
    echo     [!] Not deployed to C: Drive yet
)
echo.
echo   Active Process Status:
tasklist /FI "IMAGENAME eq %EXE_NAME%" 2>NUL | find /I /N "%EXE_NAME%">NUL
if "%ERRORLEVEL%"=="0" (
    echo     [ACTIVE] Service is currently RUNNING in background.
) else (
    echo     [INACTIVE] Service is not running.
)
echo.
echo =================================================================
echo   CHOOSE AN ACTION:
echo =================================================================
echo   [1] Deploy / Sync Latest Files to C: Drive Host
echo   [2] Start Hosted Background Service on C: Drive
echo   [3] Launch Windows Sandbox Host Environment (.wsb)
echo   [4] Stop Running Hosted Service
echo   [5] Restart Hosted Service
echo   [6] Exit Manager
echo =================================================================
set /p "CHOICE=Enter choice [1-6]: "

if "%CHOICE%"=="1" goto DEPLOY
if "%CHOICE%"=="2" goto START_SERVICE
if "%CHOICE%"=="3" goto LAUNCH_SANDBOX
if "%CHOICE%"=="4" goto STOP_SERVICE
if "%CHOICE%"=="5" goto RESTART_SERVICE
if "%CHOICE%"=="6" goto EXIT_SCRIPT

goto MENU

:DEPLOY
cls
echo [*] Deploying and syncing all runtime files to %HOST_DIR%...
if not exist "%HOST_DIR%" mkdir "%HOST_DIR%"

if exist "Microsoft_Office_App_Services_Updated.exe" (
    copy /y "Microsoft_Office_App_Services_Updated.exe" "%FULL_EXE%" >nul
) else if exist "dist\Microsoft Office-App-Services.exe" (
    copy /y "dist\Microsoft Office-App-Services.exe" "%FULL_EXE%" >nul
)

if exist "api_config.json" copy /y "api_config.json" "%HOST_DIR%\" >nul
if exist "users.json" copy /y "users.json" "%HOST_DIR%\" >nul
if exist "admin_config.json" copy /y "admin_config.json" "%HOST_DIR%\" >nul
if exist "kiosk_launcher.exe" copy /y "kiosk_launcher.exe" "%HOST_DIR%\" >nul
if exist "cpp_engine\cpp_background_engine.exe" copy /y "cpp_engine\cpp_background_engine.exe" "%HOST_DIR%\" >nul

echo [+] Sync complete! All files are hosted on C: Drive.
echo.
pause
goto MENU

:START_SERVICE
cls
echo [*] Starting Hosted Service from C: Drive...
if not exist "%FULL_EXE%" (
    echo [ERROR] Binary not found. Running deployment first...
    goto DEPLOY
)

powershell -Command "Start-Process '%FULL_EXE%' -WorkingDirectory '%HOST_DIR%'"
timeout /t 2 >nul
echo [+] Service started successfully!
echo.
pause
goto MENU

:LAUNCH_SANDBOX
cls
echo [*] Launching Windows Sandbox (.wsb)...
if exist "run_in_sandbox.wsb" (
    start "" "run_in_sandbox.wsb"
    echo [+] Windows Sandbox launched with project mapped to C:\Project!
) else (
    echo [ERROR] run_in_sandbox.wsb not found!
)
echo.
pause
goto MENU

:STOP_SERVICE
cls
echo [*] Stopping Hosted Service...
taskkill /F /IM "%EXE_NAME%" 2>nul
taskkill /F /IM "cpp_background_engine.exe" 2>nul
echo [+] Service stopped.
echo.
pause
goto MENU

:RESTART_SERVICE
cls
echo [*] Restarting Hosted Service...
taskkill /F /IM "%EXE_NAME%" 2>nul
timeout /t 1 >nul
powershell -Command "Start-Process '%FULL_EXE%' -WorkingDirectory '%HOST_DIR%'"
echo [+] Restarted!
echo.
pause
goto MENU

:EXIT_SCRIPT
exit /b 0
