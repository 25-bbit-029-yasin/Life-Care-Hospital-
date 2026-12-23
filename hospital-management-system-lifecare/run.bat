@echo off
cd /d "%~dp0"
if not exist "hms_server.exe" (
    echo hms_server.exe not found, building now...
    call build.bat
    if %ERRORLEVEL% NEQ 0 pause & exit /b %ERRORLEVEL%
)
echo Starting Life Care Hospital Server at http://localhost:8080 ...
start "" http://localhost:8080
hms_server.exe --port 8080
pause
