/**
 * MainWindow.h
 * ------------
 * The single top-level window of CalculatorApp.exe. Owns:
 *  - the CoreLoader (bridge to CalculatorCore.dll)
 *  - the owner-drawn keypad (vector<CalcButton>)
 *  - the small state machine that turns button presses into an
 *    expression string, which is handed to Calc_Evaluate() as a whole
 *    when "=" is pressed (see docs/architecture in README.md).
 */

#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <windows.h>
#include <gdiplus.h>
#include <string>
#include <vector>
#include "ButtonControl.h"
#include "CoreLoader.h"

namespace ui
{

class MainWindow
{
public:
    MainWindow();
    ~MainWindow();

    bool Create(HINSTANCE hInstance, int nCmdShow);
    int RunMessageLoop();

private:
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam);

    void OnCreate(HWND hwnd);
    void OnDestroy();
    void OnPaint();
    void OnMouseMove(int x, int y);
    void OnLButtonDown(int x, int y);
    void OnLButtonUp(int x, int y);
    void OnKeyDown(WPARAM key);
    void OnChar(WPARAM ch);
    void OnSize(int width, int height);

    void BuildLayout();                 // (re)computes m_buttons rectangles
    void PaintToBackBuffer(Gdiplus::Graphics& g);
    int  HitTestButton(int x, int y) const;

    void Execute(CalcCommand cmd);
    void AppendToken(const std::wstring& token);
    void Backspace();
    void ClearAll();
    void ToggleNegate();
    void EvaluateExpression();
    void RefreshHistoryCache();
    double CurrentDisplayValue();       // silently evaluates current buffer

    static std::wstring FormatNumber(double value);
    static std::string  Narrow(const std::wstring& w);
    static std::wstring Widen(const std::string& s);

    HWND m_hwnd = nullptr;
    HINSTANCE m_hInstance = nullptr;

    // GDI+
    ULONG_PTR m_gdiplusToken = 0;
    HDC m_memDC = nullptr;
    HBITMAP m_memBitmap = nullptr;
    int m_clientWidth = 0;
    int m_clientHeight = 0;

    // Core bridge
    CoreLoader m_core;
    CalcHandle m_calc = nullptr;
    bool m_coreReady = false;

    // Keypad model
    std::vector<CalcButton> m_buttons;
    int m_hoverIndex = -1;
    int m_pressIndex = -1;

    // Calculator state machine
    std::wstring m_typedExpression;   // live buffer, shown big
    std::wstring m_topLineText;       // "expr =" shown small, after '='
    bool m_hasError = false;
    std::wstring m_errorText;
    bool m_showHistory = true;
    std::vector<std::wstring> m_historyCache;

    RECT m_displayRect{};
    RECT m_historyRect{};
    RECT m_keypadRect{};
};

} // namespace ui

#endif // MAIN_WINDOW_H
