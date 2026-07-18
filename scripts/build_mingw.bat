@echo off
REM ============================================================
REM  build_mingw.bat
REM  Configures and builds the project with MinGW-w64 (g++) via
REM  CMake + Ninja or "MinGW Makefiles". Requires MinGW-w64 and
REM  CMake to be installed and on PATH.
REM ============================================================

setlocal
set BUILD_DIR=build-mingw

echo [1/3] Configuring (CMake + MinGW Makefiles)...
cmake -S . -B %BUILD_DIR% -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 goto :error

echo [2/3] Building...
cmake --build %BUILD_DIR%
if errorlevel 1 goto :error

echo [3/3] Done. Output in %BUILD_DIR%\bin\
echo   - CalculatorApp.exe
echo   - CalculatorCore.dll
goto :eof

:error
echo.
echo Build FAILED. See the output above for details.
exit /b 1
