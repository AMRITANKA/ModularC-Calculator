/**
 * GdiPlusRenderer.h
 * -----------------
 * Small helper namespace wrapping the GDI+ calls needed to paint the
 * calculator: rounded-rectangle buttons with soft states, the display
 * readout, and the sliding history panel. Kept separate from
 * MainWindow so the drawing code can be unit-eyeballed independently.
 */

#ifndef GDIPLUS_RENDERER_H
#define GDIPLUS_RENDERER_H

#include <windows.h>
#include <gdiplus.h>
#include <string>
#include <vector>
#include "ButtonControl.h"

namespace ui
{

class GdiPlusRenderer
{
public:
    static void DrawRoundedRect(Gdiplus::Graphics& g, const RECT& rect,
                                 int radius, Gdiplus::Color fill);

    static void DrawButton(Gdiplus::Graphics& g, const CalcButton& button);

    static void DrawDisplay(Gdiplus::Graphics& g, const RECT& rect,
                             const std::wstring& expression,
                             const std::wstring& result,
                             bool hasMemory);

    static void DrawHistoryPanel(Gdiplus::Graphics& g, const RECT& rect,
                                  const std::vector<std::wstring>& items);

    static void DrawText(Gdiplus::Graphics& g, const std::wstring& text,
                          const RECT& rect, const Gdiplus::Font& font,
                          Gdiplus::Color color,
                          Gdiplus::StringAlignment horiz,
                          Gdiplus::StringAlignment vert);

private:
    static Gdiplus::GraphicsPath RoundedRectPath(const RECT& rect, int radius);
};

} // namespace ui

#endif // GDIPLUS_RENDERER_H
