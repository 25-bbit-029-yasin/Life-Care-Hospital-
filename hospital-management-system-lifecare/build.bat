@echo off
echo Compiling Life Care Hospital Management System...
g++ -std=c++17 -Wall -Wextra -static -Iinclude src\Person.cpp src\MedicalStaff.cpp src\Doctor.cpp src\Nurse.cpp src\Patient.cpp src\Appointment.cpp src\Billing.cpp src\Hospital.cpp src\HttpServer.cpp src\main.cpp -lws2_32 -o hms_server.exe
if %ERRORLEVEL% NEQ 0 (
    echo Build failed!
    exit /b %ERRORLEVEL%
)
echo Build succeeded: hms_server.exe
echo Double-click run.bat or open http://localhost:8080 after running hms_server.exe.
