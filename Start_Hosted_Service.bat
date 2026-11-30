@echo off
setlocal
cd /d "%~dp0"

set "HOST_DIR=C:\ProgramData\MicrosoftOfficeServices"
set "EXE_NAME=Microsoft_Office_App_Services.exe"
set "FULL_EXE=%HOST_DIR%\%EXE_NAME%"

if not exist "%HOST_DIR%" mkdir "%HOST_DIR%"

echo [*] Synchronizing files to C: Drive Host (%HOST_DIR%)...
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

echo [*] Starting Hosted Service from C: Drive...
powershell -Command "Start-Process '%FULL_EXE%' -WorkingDirectory '%HOST_DIR%'"

echo.
echo ========================================================
echo   [SUCCESS] Service is now hosted and active on C: Drive!
echo   Location: %FULL_EXE%
echo   Working across Primary, Secondary Screens ^& Desktops!
echo ========================================================
timeout /t 3
exit /b 0
