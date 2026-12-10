@echo off
setlocal
cd /d "%~dp0"

where g++ >nul 2>nul
if %errorlevel% neq 0 (
    echo [Error] g++ compiler was not found in PATH.
    echo Please install MinGW-w64 / GCC and try again.
    pause
    exit /b 1
)

echo Compiling Student Attendance Manager (C++14 OOP)...
g++ -std=c++14 -Wall -Wextra -pedantic -O2 -Iinclude ^
    src/Date.cpp ^
    src/Person.cpp ^
    src/Student.cpp ^
    src/Instructor.cpp ^
    src/AttendancePolicy.cpp ^
    src/Course.cpp ^
    src/AttendanceRecord.cpp ^
    src/ReportExporter.cpp ^
    src/FileStorage.cpp ^
    src/AttendanceManager.cpp ^
    src/ConsoleUI.cpp ^
    src/main.cpp ^
    -o attendance_manager.exe

if %errorlevel% neq 0 (
    echo [Error] Compilation failed.
    pause
    exit /b 1
)

echo [OK] Build succeeded. Launching Student Attendance Manager...
echo.
attendance_manager.exe %*
