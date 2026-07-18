/**
 * ButtonControl.h
 * ---------------
 * Lightweight (non-HWND) button model. The whole keypad is owner-drawn
 * directly onto the main window's client area via GDI+ (see
 * GdiPlusRenderer.h) rather than using real Win32 BUTTON controls, which
 * gives full control over rounded corners, hover/press states and
 * per-pixel styling ("rich, professional" look).
 */

#ifndef BUTTON_CONTROL_H
#define BUTTON_CONTROL_H

#include <windows.h>
#include <string>

namespace ui
{

enum class ButtonStyle
{
    Digit,   // 0-9, decimal point
    Function,// operators, parentheses, memory, clear, backspace
    Accent   // "=" (primary call to action)
};

enum class ButtonState
{
    Normal,
    Hover,
    Pressed
};

/* Logical command sent to MainWindow::OnCommand() when a button fires. */
enum class CalcCommand
{
    None = 0,
    Digit0, Digit1, Digit2, Digit3, Digit4,
    Digit5, Digit6, Digit7, Digit8, Digit9,
    Decimal,
    Add, Subtract, Multiply, Divide, Power, Percent,
    OpenParen, CloseParen,
    Equals,
    Clear,       // C  - clear everything
    ClearEntry,  // CE - clear current entry only
    Backspace,
    Negate,      // +/-
    Sqrt, Square, Sin, Cos, Tan, Log, Ln,
    MemoryAdd, MemorySubtract, MemoryRecall, MemoryClear, MemoryStore,
    ToggleHistory
};

struct CalcButton
{
    RECT bounds{};
    std::wstring label;
    CalcCommand command = CalcCommand::None;
    ButtonStyle style = ButtonStyle::Digit;
    ButtonState state = ButtonState::Normal;

    bool HitTest(POINT pt) const
    {
        return PtInRect(&bounds, pt) != FALSE;
    }
};

} // namespace ui

#endif // BUTTON_CONTROL_H
