@echo off
setlocal
cd /d "%~dp0"
title WasteRoute - build and run

rem Put Qt's MinGW compiler and Qt DLLs on PATH for this window only.
for /d %%D in ("C:\Qt\Tools\mingw*_64") do set "PATH=%%D\bin;%PATH%"
for /d %%D in ("C:\Qt\6.*\mingw_64") do set "PATH=%%D\bin;%PATH%"

rem Configure only the first time (or after the build folder is deleted),
rem so a fresh copy of the project never hits "build is not a directory".
if not exist "build\CMakeCache.txt" (
    echo Configuring WasteRoute...
    cmake -S . -B build -G "MinGW Makefiles"
    if errorlevel 1 goto :error
)

echo Building WasteRoute...
cmake --build build
if errorlevel 1 goto :error

echo Starting WasteRoute...
if exist ".\build\WasteRoute.exe" (
    ".\build\WasteRoute.exe"
    exit /b 0
)
if exist ".\build\Release\WasteRoute.exe" (
    ".\build\Release\WasteRoute.exe"
    exit /b 0
)
if exist ".\build\Debug\WasteRoute.exe" (
    ".\build\Debug\WasteRoute.exe"
    exit /b 0
)

echo Build finished but WasteRoute.exe was not found in the build folder.
goto :error

:error
echo.
echo Something failed - the real error is in the output above.
pause
exit /b 1
