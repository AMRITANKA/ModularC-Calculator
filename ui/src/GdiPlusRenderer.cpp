#include "GdiPlusRenderer.h"
#include "Theme.h"

using namespace Gdiplus;

namespace ui
{

Gdiplus::GraphicsPath GdiPlusRenderer::RoundedRectPath(const RECT& rect, int radius)
{
    GraphicsPath path;
    int d = radius * 2;
    int x = rect.left, y = rect.top;
    int w = rect.right - rect.left, h = rect.bottom - rect.top;

    path.AddArc(x, y, d, d, 180, 90);
    path.AddArc(x + w - d, y, d, d, 270, 90);
    path.AddArc(x + w - d, y + h - d, d, d, 0, 90);
    path.AddArc(x, y + h - d, d, d, 90, 90);
    path.CloseFigure();
    return path;
}

void GdiPlusRenderer::DrawRoundedRect(Graphics& g, const RECT& rect, int radius, Color fill)
{
    GraphicsPath path = RoundedRectPath(rect, radius);
    SolidBrush brush(fill);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.FillPath(&brush, &path);
}

void GdiPlusRenderer::DrawText(Graphics& g, const std::wstring& text, const RECT& rect,
                                const Font& font, Color color,
                                StringAlignment horiz, StringAlignment vert)
{
    RectF layout(static_cast<REAL>(rect.left), static_cast<REAL>(rect.top),
                 static_cast<REAL>(rect.right - rect.left),
                 static_cast<REAL>(rect.bottom - rect.top));
    StringFormat format;
    format.SetAlignment(horiz);
    format.SetLineAlignment(vert);
    SolidBrush brush(color);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    g.DrawString(text.c_str(), -1, &font, layout, &format, &brush);
}

void GdiPlusRenderer::DrawButton(Graphics& g, const CalcButton& button)
{
    Color bg;
    Color fg;

    // Pick colors based on style + interaction state.
    COLORREF crBg;
    COLORREF crFg = (button.style == ButtonStyle::Accent) ? Theme::ButtonTextAccent : Theme::ButtonText;

    switch (button.style)
    {
        case ButtonStyle::Digit:
            crBg = (button.state == ButtonState::Pressed) ? Theme::ButtonDigitBgPress
                 : (button.state == ButtonState::Hover)   ? Theme::ButtonDigitBgHover
                                                           : Theme::ButtonDigitBg;
            break;
        case ButtonStyle::Function:
            crBg = (button.state == ButtonState::Pressed) ? Theme::ButtonFuncBgPress
                 : (button.state == ButtonState::Hover)   ? Theme::ButtonFuncBgHover
                                                           : Theme::ButtonFuncBg;
            break;
        case ButtonStyle::Accent:
        default:
            crBg = (button.state == ButtonState::Pressed) ? Theme::ButtonAccentBgPress
                 : (button.state == ButtonState::Hover)   ? Theme::ButtonAccentBgHover
                                                           : Theme::ButtonAccentBg;
            break;
    }

    bg = Color(255, GetRValue(crBg), GetGValue(crBg), GetBValue(crBg));
    fg = Color(255, GetRValue(crFg), GetGValue(crFg), GetBValue(crFg));

    DrawRoundedRect(g, button.bounds, Theme::ButtonCornerRadius, bg);

    FontFamily family(Theme::FontFamily);
    Font font(&family, 16.0f, FontStyleRegular, UnitPixel);
    DrawText(g, button.label, button.bounds, font, fg,
              StringAlignmentCenter, StringAlignmentCenter);
}

void GdiPlusRenderer::DrawDisplay(Graphics& g, const RECT& rect,
                                    const std::wstring& expression,
                                    const std::wstring& result,
                                    bool hasMemory)
{
    Color bg(255, GetRValue(Theme::DisplayBackground),
             GetGValue(Theme::DisplayBackground), GetBValue(Theme::DisplayBackground));
    SolidBrush bgBrush(bg);
    Rect r(rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top);
    g.FillRectangle(&bgBrush, r);

    FontFamily family(Theme::FontFamily);

    // Small expression line (top)
    RECT exprRect = { rect.left + 20, rect.top + 10, rect.right - 20, rect.top + 45 };
    Font subFont(&family, 14.0f, FontStyleRegular, UnitPixel);
    Color subColor(255, GetRValue(Theme::DisplayTextSub), GetGValue(Theme::DisplayTextSub), GetBValue(Theme::DisplayTextSub));
    DrawText(g, (hasMemory ? L"M  " : L"") + expression, exprRect, subFont, subColor,
              StringAlignmentFar, StringAlignmentCenter);

    // Big result line (bottom)
    RECT resultRect = { rect.left + 20, rect.top + 45, rect.right - 20, rect.bottom - 10 };
    Font mainFont(&family, 40.0f, FontStyleRegular, UnitPixel);
    Color mainColor(255, GetRValue(Theme::DisplayTextMain), GetGValue(Theme::DisplayTextMain), GetBValue(Theme::DisplayTextMain));
    DrawText(g, result, resultRect, mainFont, mainColor,
              StringAlignmentFar, StringAlignmentCenter);
}

void GdiPlusRenderer::DrawHistoryPanel(Graphics& g, const RECT& rect,
                                         const std::vector<std::wstring>& items)
{
    Color bg(255, GetRValue(Theme::HistoryBackground), GetGValue(Theme::HistoryBackground), GetBValue(Theme::HistoryBackground));
    SolidBrush bgBrush(bg);
    Rect r(rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top);
    g.FillRectangle(&bgBrush, r);

    FontFamily family(Theme::FontFamily);
    Font headerFont(&family, 15.0f, FontStyleBold, UnitPixel);
    Color textColor(255, GetRValue(Theme::HistoryText), GetGValue(Theme::HistoryText), GetBValue(Theme::HistoryText));

    RECT headerRect = { rect.left + 16, rect.top + 12, rect.right - 16, rect.top + 40 };
    DrawText(g, L"History", headerRect, headerFont, textColor,
              StringAlignmentNear, StringAlignmentCenter);

    Font itemFont(&family, 13.0f, FontStyleRegular, UnitPixel);
    int y = rect.top + 50;
    const int itemHeight = 34;
    // Newest first
    for (auto it = items.rbegin(); it != items.rend(); ++it)
    {
        if (y + itemHeight > rect.bottom) break;
        RECT itemRect = { rect.left + 16, y, rect.right - 16, y + itemHeight };
        DrawText(g, *it, itemRect, itemFont, textColor,
                  StringAlignmentNear, StringAlignmentCenter);
        y += itemHeight;
    }

    if (items.empty())
    {
        RECT emptyRect = { rect.left + 16, rect.top + 60, rect.right - 16, rect.top + 100 };
        Color dim(255, 0x70, 0x70, 0x70);
        DrawText(g, L"No history yet", emptyRect, itemFont, dim,
                  StringAlignmentNear, StringAlignmentCenter);
    }
}

} // namespace ui
