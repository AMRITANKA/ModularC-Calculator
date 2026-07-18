@echo off
REM ============================================================
REM  build_msvc.bat
REM  Configures and builds the project with Visual Studio's MSVC
REM  toolchain via CMake. Run this from a "Developer Command
REM  Prompt for VS" (or after calling vcvars64.bat) so cl.exe and
REM  cmake are on PATH.
REM ============================================================

setlocal
set BUILD_DIR=build
set CONFIG=Release

echo [1/3] Configuring (CMake + MSVC, x64)...
cmake -S . -B %BUILD_DIR% -G "Visual Studio 17 2022" -A x64
if errorlevel 1 goto :error

echo [2/3] Building (%CONFIG%)...
cmake --build %BUILD_DIR% --config %CONFIG%
if errorlevel 1 goto :error

echo [3/3] Done. Output in %BUILD_DIR%\bin\%CONFIG%\
echo   - CalculatorApp.exe
echo   - CalculatorCore.dll
goto :eof

:error
echo.
echo Build FAILED. See the output above for details.
exit /b 1
