/**
 * main.cpp
 * --------
 * WinMain entry point. Kept intentionally tiny: all real behavior
 * lives in MainWindow (and, across the DLL boundary, in
 * CalculatorCore.dll). See README.md for the full architecture.
 */

#include <windows.h>
#include "MainWindow.h"

int APIENTRY wWinMain(HINSTANCE hInstance, HINSTANCE /*hPrevInstance*/,
                       LPWSTR /*lpCmdLine*/, int nCmdShow)
{
    ui::MainWindow window;
    if (!window.Create(hInstance, nCmdShow))
    {
        return 1;
    }
    return window.RunMessageLoop();
}
