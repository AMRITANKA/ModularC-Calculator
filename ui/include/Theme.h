/**
 * Theme.h
 * -------
 * Central place for every color, font and metric used by the UI so the
 * whole app can be re-skinned by editing one file. Modeled loosely on
 * the Windows 11 Calculator's dark theme (flat, rounded, accent color).
 */

#ifndef THEME_H
#define THEME_H

#include <windows.h>

namespace ui
{

struct Theme
{
    // --- Colors (0x00BBGGRR order for COLORREF / RGB macro) ---
    static constexpr COLORREF WindowBackground   = RGB(0x1E, 0x1E, 0x1F);
    static constexpr COLORREF DisplayBackground  = RGB(0x1E, 0x1E, 0x1F);
    static constexpr COLORREF DisplayTextMain    = RGB(0xFF, 0xFF, 0xFF);
    static constexpr COLORREF DisplayTextSub     = RGB(0x9A, 0x9A, 0x9A);

    static constexpr COLORREF ButtonDigitBg      = RGB(0x2B, 0x2B, 0x2C);
    static constexpr COLORREF ButtonDigitBgHover  = RGB(0x39, 0x39, 0x3B);
    static constexpr COLORREF ButtonDigitBgPress  = RGB(0x45, 0x45, 0x48);

    static constexpr COLORREF ButtonFuncBg       = RGB(0x2F, 0x2F, 0x33);
    static constexpr COLORREF ButtonFuncBgHover   = RGB(0x3D, 0x3D, 0x42);
    static constexpr COLORREF ButtonFuncBgPress   = RGB(0x4A, 0x4A, 0x50);

    static constexpr COLORREF ButtonAccentBg     = RGB(0x00, 0x78, 0xD4); // Windows accent blue
    static constexpr COLORREF ButtonAccentBgHover = RGB(0x1B, 0x8A, 0xE0);
    static constexpr COLORREF ButtonAccentBgPress = RGB(0x00, 0x60, 0xAE);

    static constexpr COLORREF ButtonText         = RGB(0xF2, 0xF2, 0xF2);
    static constexpr COLORREF ButtonTextAccent    = RGB(0xFF, 0xFF, 0xFF);

    static constexpr COLORREF HistoryBackground  = RGB(0x25, 0x25, 0x26);
    static constexpr COLORREF HistoryText        = RGB(0xC8, 0xC8, 0xC8);
    static constexpr COLORREF DividerColor       = RGB(0x38, 0x38, 0x3A);

    // --- Layout metrics (logical pixels @ 96 DPI, scaled at runtime) ---
    static constexpr int WindowWidth   = 380;
    static constexpr int WindowHeight  = 620;
    static constexpr int HistoryPanelWidth = 260;

    static constexpr int DisplayHeight = 130;
    static constexpr int ButtonGap     = 8;
    static constexpr int ButtonCornerRadius = 10;

    static constexpr int GridCols = 4;
    static constexpr int GridRows = 6;

    // --- Font faces ---
    static constexpr wchar_t FontFamily[]      = L"Segoe UI";
    static constexpr wchar_t FontFamilyDigits[] = L"Segoe UI Semilight";
};

} // namespace ui

#endif // THEME_H
