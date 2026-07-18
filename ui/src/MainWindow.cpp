#include "MainWindow.h"
#include "GdiPlusRenderer.h"
#include "Theme.h"
#include "resource.h"
#include <windowsx.h>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <algorithm>

using namespace Gdiplus;

namespace
{
    const wchar_t kClassName[] = L"CalculatorAppWindowClass";
    ui::MainWindow* g_windowForCreation = nullptr; // bridges WM_NCCREATE -> instance
}

namespace ui
{

/* ---------------------------------------------------------------------
 * Static button table: {row, colStart, colSpan, label, command, style}
 * Grid is 5 columns wide. Rows are laid out top-to-bottom under the
 * display. See README.md "Keypad Layout" section for a picture.
 * ------------------------------------------------------------------- */
struct ButtonDef
{
    int row, col, span;
    const wchar_t* label;
    CalcCommand command;
    ButtonStyle style;
};

static const ButtonDef kButtonDefs[] = {
    // row 0 - memory
    {0, 0, 1, L"MC",  CalcCommand::MemoryClear,   ButtonStyle::Function},
    {0, 1, 1, L"MR",  CalcCommand::MemoryRecall,  ButtonStyle::Function},
    {0, 2, 1, L"M+",  CalcCommand::MemoryAdd,     ButtonStyle::Function},
    {0, 3, 1, L"M-",  CalcCommand::MemorySubtract,ButtonStyle::Function},
    {0, 4, 1, L"MS",  CalcCommand::MemoryStore,   ButtonStyle::Function},

    // row 1 - trig / parens
    {1, 0, 1, L"sin", CalcCommand::Sin,        ButtonStyle::Function},
    {1, 1, 1, L"cos", CalcCommand::Cos,        ButtonStyle::Function},
    {1, 2, 1, L"tan", CalcCommand::Tan,        ButtonStyle::Function},
    {1, 3, 1, L"(",   CalcCommand::OpenParen,  ButtonStyle::Function},
    {1, 4, 1, L")",   CalcCommand::CloseParen, ButtonStyle::Function},

    // row 2 - sqrt / square / power / percent / backspace
    {2, 0, 1, L"\u221A",  CalcCommand::Sqrt,     ButtonStyle::Function}, // √
    {2, 1, 1, L"x\u00B2", CalcCommand::Square,   ButtonStyle::Function}, // x²
    {2, 2, 1, L"^",       CalcCommand::Power,    ButtonStyle::Function},
    {2, 3, 1, L"%",       CalcCommand::Percent,  ButtonStyle::Function},
    {2, 4, 1, L"\u232B",  CalcCommand::Backspace,ButtonStyle::Function}, // ⌫

    // row 3
    {3, 0, 1, L"C", CalcCommand::Clear,  ButtonStyle::Function},
    {3, 1, 1, L"7", CalcCommand::Digit7, ButtonStyle::Digit},
    {3, 2, 1, L"8", CalcCommand::Digit8, ButtonStyle::Digit},
    {3, 3, 1, L"9", CalcCommand::Digit9, ButtonStyle::Digit},
    {3, 4, 1, L"\u00F7", CalcCommand::Divide, ButtonStyle::Function}, // ÷

    // row 4
    {4, 0, 1, L"CE",CalcCommand::ClearEntry, ButtonStyle::Function},
    {4, 1, 1, L"4", CalcCommand::Digit4, ButtonStyle::Digit},
    {4, 2, 1, L"5", CalcCommand::Digit5, ButtonStyle::Digit},
    {4, 3, 1, L"6", CalcCommand::Digit6, ButtonStyle::Digit},
    {4, 4, 1, L"\u00D7", CalcCommand::Multiply, ButtonStyle::Function}, // ×

    // row 5
    {5, 0, 1, L"+/-", CalcCommand::Negate, ButtonStyle::Function},
    {5, 1, 1, L"1", CalcCommand::Digit1, ButtonStyle::Digit},
    {5, 2, 1, L"2", CalcCommand::Digit2, ButtonStyle::Digit},
    {5, 3, 1, L"3", CalcCommand::Digit3, ButtonStyle::Digit},
    {5, 4, 1, L"\u2212", CalcCommand::Subtract, ButtonStyle::Function}, // −

    // row 6 - 0 spans 2 cols, '=' spans 2 cols (accent)
    {6, 0, 2, L"0", CalcCommand::Digit0,  ButtonStyle::Digit},
    {6, 2, 1, L".", CalcCommand::Decimal, ButtonStyle::Digit},
    {6, 3, 2, L"=", CalcCommand::Equals,  ButtonStyle::Accent},
};
static const int kButtonDefCount = sizeof(kButtonDefs) / sizeof(kButtonDefs[0]);
static const int kGridRows = 7;
static const int kGridCols = 5;

/* ===================================================================
 * Construction / window creation
 * =================================================================== */

MainWindow::MainWindow() = default;

MainWindow::~MainWindow()
{
    if (m_coreReady && m_calc)
    {
        m_core.Destroy(m_calc);
    }
    if (m_memDC) DeleteDC(m_memDC);
    if (m_memBitmap) DeleteObject(m_memBitmap);
    if (m_gdiplusToken) GdiplusShutdown(m_gdiplusToken);
}

bool MainWindow::Create(HINSTANCE hInstance, int nCmdShow)
{
    m_hInstance = hInstance;

    GdiplusStartupInput gdiInput;
    if (GdiplusStartup(&m_gdiplusToken, &gdiInput, nullptr) != Ok)
    {
        MessageBoxW(nullptr, L"Failed to initialize GDI+.", L"Calculator", MB_ICONERROR);
        return false;
    }

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = &MainWindow::WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr; // we paint everything ourselves
    wc.lpszClassName = kClassName;
    wc.hIcon = LoadIconW(hInstance, MAKEINTRESOURCEW(IDI_APP_ICON));
    wc.hIconSm = wc.hIcon;

    if (!RegisterClassExW(&wc))
    {
        MessageBoxW(nullptr, L"Failed to register window class.", L"Calculator", MB_ICONERROR);
        return false;
    }

    RECT r{0, 0, Theme::WindowWidth + Theme::HistoryPanelWidth, Theme::WindowHeight};
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX & ~WS_THICKFRAME, FALSE);

    g_windowForCreation = this;
    m_hwnd = CreateWindowExW(
        0, kClassName, L"Calculator",
        (WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX & ~WS_THICKFRAME) | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT,
        r.right - r.left, r.bottom - r.top,
        nullptr, nullptr, hInstance, nullptr);

    if (!m_hwnd)
    {
        MessageBoxW(nullptr, L"Failed to create the main window.", L"Calculator", MB_ICONERROR);
        return false;
    }

    ShowWindow(m_hwnd, nCmdShow);
    UpdateWindow(m_hwnd);
    return true;
}

int MainWindow::RunMessageLoop()
{
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

/* ===================================================================
 * Window procedure
 * =================================================================== */

LRESULT CALLBACK MainWindow::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    MainWindow* self = nullptr;
    if (msg == WM_NCCREATE)
    {
        self = g_windowForCreation;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->m_hwnd = hwnd;
    }
    else
    {
        self = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    if (self)
    {
        return self->HandleMessage(msg, wParam, lParam);
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT MainWindow::HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
            OnCreate(m_hwnd);
            return 0;
        case WM_SIZE:
            OnSize(LOWORD(lParam), HIWORD(lParam));
            return 0;
        case WM_PAINT:
            OnPaint();
            return 0;
        case WM_MOUSEMOVE:
            OnMouseMove(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;
        case WM_LBUTTONDOWN:
            OnLButtonDown(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;
        case WM_LBUTTONUP:
            OnLButtonUp(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;
        case WM_KEYDOWN:
            OnKeyDown(wParam);
            return 0;
        case WM_CHAR:
            OnChar(wParam);
            return 0;
        case WM_ERASEBKGND:
            return 1; // avoid flicker; we double-buffer in WM_PAINT
        case WM_DESTROY:
            OnDestroy();
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcW(m_hwnd, msg, wParam, lParam);
    }
}

/* ===================================================================
 * Lifecycle handlers
 * =================================================================== */

void MainWindow::OnCreate(HWND hwnd)
{
    m_hwnd = hwnd;

    m_coreReady = m_core.Load();
    if (m_coreReady)
    {
        m_calc = m_core.Create();
        m_coreReady = (m_calc != nullptr);
    }

    if (!m_coreReady)
    {
        MessageBoxW(hwnd,
            L"CalculatorCore.dll could not be loaded.\n"
            L"Make sure CalculatorCore.dll is in the same folder as CalculatorApp.exe.",
            L"Calculator - Core module missing", MB_ICONERROR);
    }

    BuildLayout();
}

void MainWindow::OnDestroy()
{
    if (m_coreReady && m_calc)
    {
        m_core.Destroy(m_calc);
        m_calc = nullptr;
    }
}

void MainWindow::OnSize(int width, int height)
{
    m_clientWidth = width;
    m_clientHeight = height;

    if (m_memDC) { DeleteDC(m_memDC); m_memDC = nullptr; }
    if (m_memBitmap) { DeleteObject(m_memBitmap); m_memBitmap = nullptr; }

    if (width > 0 && height > 0)
    {
        HDC screenDC = GetDC(m_hwnd);
        m_memDC = CreateCompatibleDC(screenDC);
        m_memBitmap = CreateCompatibleBitmap(screenDC, width, height);
        SelectObject(m_memDC, m_memBitmap);
        ReleaseDC(m_hwnd, screenDC);
    }

    BuildLayout();
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

/* ===================================================================
 * Layout
 * =================================================================== */

void MainWindow::BuildLayout()
{
    int width = m_clientWidth > 0 ? m_clientWidth : (Theme::WindowWidth + Theme::HistoryPanelWidth);
    int height = m_clientHeight > 0 ? m_clientHeight : Theme::WindowHeight;

    int historyWidth = m_showHistory ? Theme::HistoryPanelWidth : 0;
    int calcWidth = width - historyWidth;

    m_displayRect = { 0, 0, calcWidth, Theme::DisplayHeight };
    m_keypadRect  = { 0, Theme::DisplayHeight, calcWidth, height };
    m_historyRect = { calcWidth, 0, width, height };

    m_buttons.clear();
    m_buttons.reserve(kButtonDefCount);

    int gap = Theme::ButtonGap;
    int gridW = m_keypadRect.right - m_keypadRect.left - gap * (kGridCols + 1);
    int gridH = m_keypadRect.bottom - m_keypadRect.top - gap * (kGridRows + 1);
    int cellW = gridW / kGridCols;
    int cellH = gridH / kGridRows;

    for (int i = 0; i < kButtonDefCount; ++i)
    {
        const ButtonDef& def = kButtonDefs[i];
        CalcButton btn;
        btn.label = def.label;
        btn.command = def.command;
        btn.style = def.style;

        int x = m_keypadRect.left + gap + def.col * (cellW + gap);
        int y = m_keypadRect.top + gap + def.row * (cellH + gap);
        int w = cellW * def.span + gap * (def.span - 1);
        int h = cellH;

        btn.bounds = { x, y, x + w, y + h };
        m_buttons.push_back(btn);
    }
}

int MainWindow::HitTestButton(int x, int y) const
{
    POINT pt{ x, y };
    for (size_t i = 0; i < m_buttons.size(); ++i)
    {
        if (m_buttons[i].HitTest(pt)) return static_cast<int>(i);
    }
    return -1;
}

/* ===================================================================
 * Painting
 * =================================================================== */

void MainWindow::OnPaint()
{
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(m_hwnd, &ps);

    if (m_memDC)
    {
        Graphics g(m_memDC);
        PaintToBackBuffer(g);
        BitBlt(hdc, 0, 0, m_clientWidth, m_clientHeight, m_memDC, 0, 0, SRCCOPY);
    }

    EndPaint(m_hwnd, &ps);
}

void MainWindow::PaintToBackBuffer(Gdiplus::Graphics& g)
{
    Color bg(255, GetRValue(Theme::WindowBackground), GetGValue(Theme::WindowBackground), GetBValue(Theme::WindowBackground));
    SolidBrush bgBrush(bg);
    g.FillRectangle(&bgBrush, Rect(0, 0, m_clientWidth, m_clientHeight));

    std::wstring bigText = m_hasError ? L"Error" : (m_typedExpression.empty() ? L"0" : m_typedExpression);
    std::wstring smallText = m_hasError ? m_errorText : m_topLineText;
    bool hasMemory = m_coreReady && m_core.MemoryHasValue(m_calc) != 0;

    GdiPlusRenderer::DrawDisplay(g, m_displayRect, smallText, bigText, hasMemory);

    for (const auto& btn : m_buttons)
    {
        GdiPlusRenderer::DrawButton(g, btn);
    }

    if (m_showHistory)
    {
        GdiPlusRenderer::DrawHistoryPanel(g, m_historyRect, m_historyCache);
    }

    if (!m_coreReady)
    {
        RECT warn = { 10, m_displayRect.bottom + 4, m_displayRect.right - 10, m_displayRect.bottom + 28 };
        FontFamily family(Theme::FontFamily);
        Font warnFont(&family, 11.0f, FontStyleRegular, UnitPixel);
        GdiPlusRenderer::DrawText(g, L"CalculatorCore.dll not found next to the .exe",
                                    warn, warnFont, Color(255, 0xE8, 0x5B, 0x5B),
                                    StringAlignmentNear, StringAlignmentCenter);
    }
}

/* ===================================================================
 * Input handling
 * =================================================================== */

void MainWindow::OnMouseMove(int x, int y)
{
    int idx = HitTestButton(x, y);
    if (idx != m_hoverIndex)
    {
        if (m_hoverIndex >= 0 && m_buttons[m_hoverIndex].state != ButtonState::Pressed)
        {
            m_buttons[m_hoverIndex].state = ButtonState::Normal;
        }
        m_hoverIndex = idx;
        if (idx >= 0 && m_pressIndex != idx)
        {
            m_buttons[idx].state = ButtonState::Hover;
        }
        InvalidateRect(m_hwnd, nullptr, FALSE);

        TRACKMOUSEEVENT tme{ sizeof(tme), TME_LEAVE, m_hwnd, 0 };
        TrackMouseEvent(&tme);
    }
}

void MainWindow::OnLButtonDown(int x, int y)
{
    int idx = HitTestButton(x, y);
    if (idx >= 0)
    {
        SetCapture(m_hwnd);
        m_pressIndex = idx;
        m_buttons[idx].state = ButtonState::Pressed;
        InvalidateRect(m_hwnd, nullptr, FALSE);
    }
}

void MainWindow::OnLButtonUp(int x, int y)
{
    ReleaseCapture();
    if (m_pressIndex >= 0)
    {
        int idx = HitTestButton(x, y);
        m_buttons[m_pressIndex].state = ButtonState::Normal;
        if (idx == m_pressIndex)
        {
            Execute(m_buttons[idx].command);
        }
        m_pressIndex = -1;
        InvalidateRect(m_hwnd, nullptr, FALSE);
    }
}

void MainWindow::OnChar(WPARAM ch)
{
    wchar_t c = static_cast<wchar_t>(ch);
    if (c >= L'0' && c <= L'9') { AppendToken(std::wstring(1, c)); return; }
    switch (c)
    {
        case L'.': AppendToken(L"."); break;
        case L'+': AppendToken(L"+"); break;
        case L'-': AppendToken(L"-"); break;
        case L'*': AppendToken(L"*"); break;
        case L'/': AppendToken(L"/"); break;
        case L'^': AppendToken(L"^"); break;
        case L'%': AppendToken(L"%"); break;
        case L'(': AppendToken(L"("); break;
        case L')': AppendToken(L")"); break;
        case L'\r': EvaluateExpression(); break;
        case 8 /* backspace */: Backspace(); break;
        default: break;
    }
}

void MainWindow::OnKeyDown(WPARAM key)
{
    switch (key)
    {
        case VK_RETURN: EvaluateExpression(); break;
        case VK_BACK:   Backspace(); break;
        case VK_ESCAPE: ClearAll(); break;
        case VK_DELETE: ClearAll(); break;
        default: break;
    }
}

/* ===================================================================
 * Calculator command execution
 * =================================================================== */

void MainWindow::Execute(CalcCommand cmd)
{
    if (!m_coreReady && cmd != CalcCommand::Clear) return;

    switch (cmd)
    {
        case CalcCommand::Digit0: AppendToken(L"0"); break;
        case CalcCommand::Digit1: AppendToken(L"1"); break;
        case CalcCommand::Digit2: AppendToken(L"2"); break;
        case CalcCommand::Digit3: AppendToken(L"3"); break;
        case CalcCommand::Digit4: AppendToken(L"4"); break;
        case CalcCommand::Digit5: AppendToken(L"5"); break;
        case CalcCommand::Digit6: AppendToken(L"6"); break;
        case CalcCommand::Digit7: AppendToken(L"7"); break;
        case CalcCommand::Digit8: AppendToken(L"8"); break;
        case CalcCommand::Digit9: AppendToken(L"9"); break;
        case CalcCommand::Decimal: AppendToken(L"."); break;

        case CalcCommand::Add:      AppendToken(L"+"); break;
        case CalcCommand::Subtract: AppendToken(L"-"); break;
        case CalcCommand::Multiply: AppendToken(L"*"); break;
        case CalcCommand::Divide:   AppendToken(L"/"); break;
        case CalcCommand::Power:    AppendToken(L"^"); break;
        case CalcCommand::Percent:  AppendToken(L"%"); break;
        case CalcCommand::OpenParen:  AppendToken(L"("); break;
        case CalcCommand::CloseParen: AppendToken(L")"); break;

        case CalcCommand::Sqrt:   AppendToken(L"sqrt("); break;
        case CalcCommand::Square: AppendToken(L"^2"); break;
        case CalcCommand::Sin:    AppendToken(L"sin("); break;
        case CalcCommand::Cos:    AppendToken(L"cos("); break;
        case CalcCommand::Tan:    AppendToken(L"tan("); break;
        case CalcCommand::Log:    AppendToken(L"log("); break;
        case CalcCommand::Ln:     AppendToken(L"ln("); break;

        case CalcCommand::Clear:
        case CalcCommand::ClearEntry:
            ClearAll();
            break;
        case CalcCommand::Backspace:
            Backspace();
            break;
        case CalcCommand::Negate:
            ToggleNegate();
            break;
        case CalcCommand::Equals:
            EvaluateExpression();
            break;

        case CalcCommand::MemoryAdd:
            m_core.MemoryAdd(m_calc, CurrentDisplayValue());
            break;
        case CalcCommand::MemorySubtract:
            m_core.MemorySubtract(m_calc, CurrentDisplayValue());
            break;
        case CalcCommand::MemoryStore:
            m_core.MemoryStore(m_calc, CurrentDisplayValue());
            break;
        case CalcCommand::MemoryRecall:
        {
            double v = m_core.MemoryRecall(m_calc);
            AppendToken(FormatNumber(v));
            break;
        }
        case CalcCommand::MemoryClear:
            m_core.MemoryClear(m_calc);
            break;

        case CalcCommand::ToggleHistory:
            m_showHistory = !m_showHistory;
            BuildLayout();
            break;

        default: break;
    }

    InvalidateRect(m_hwnd, nullptr, FALSE);
}

void MainWindow::AppendToken(const std::wstring& token)
{
    if (m_hasError)
    {
        // Recover gracefully: an error clears itself as soon as the user
        // starts typing again, rather than requiring an explicit Clear.
        m_typedExpression.clear();
        m_hasError = false;
        m_errorText.clear();
    }
    m_typedExpression += token;
}

void MainWindow::Backspace()
{
    if (m_hasError)
    {
        ClearAll();
        return;
    }
    if (!m_typedExpression.empty())
    {
        m_typedExpression.pop_back();
    }
}

void MainWindow::ClearAll()
{
    m_typedExpression.clear();
    m_topLineText.clear();
    m_hasError = false;
    m_errorText.clear();
}

void MainWindow::ToggleNegate()
{
    const std::wstring prefix = L"-(";
    if (m_typedExpression.size() >= 3 &&
        m_typedExpression.compare(0, 2, prefix) == 0 &&
        m_typedExpression.back() == L')')
    {
        m_typedExpression = m_typedExpression.substr(2, m_typedExpression.size() - 3);
    }
    else if (!m_typedExpression.empty())
    {
        m_typedExpression = prefix + m_typedExpression + L")";
    }
}

void MainWindow::EvaluateExpression()
{
    if (!m_coreReady || m_typedExpression.empty()) return;

    int errorCode = 0;
    std::string narrow = Narrow(m_typedExpression);
    double result = m_core.Evaluate(m_calc, narrow.c_str(), &errorCode);

    if (errorCode == 0 /* CALC_OK */)
    {
        m_topLineText = m_typedExpression + L" =";
        m_typedExpression = FormatNumber(result);
        m_hasError = false;
        m_errorText.clear();
    }
    else
    {
        m_hasError = true;
        m_errorText = Widen(m_core.GetErrorMessage(errorCode));
    }

    RefreshHistoryCache();
}

double MainWindow::CurrentDisplayValue()
{
    if (!m_coreReady || m_typedExpression.empty()) return 0.0;
    int errorCode = 0;
    std::string narrow = Narrow(m_typedExpression);
    double v = m_core.Evaluate(m_calc, narrow.c_str(), &errorCode);
    RefreshHistoryCache();
    return (errorCode == 0) ? v : 0.0;
}

void MainWindow::RefreshHistoryCache()
{
    m_historyCache.clear();
    if (!m_coreReady) return;

    int count = m_core.GetHistoryCount(m_calc);
    char buffer[256];
    for (int i = 0; i < count; ++i)
    {
        if (m_core.GetHistoryItem(m_calc, i, buffer, sizeof(buffer)))
        {
            m_historyCache.push_back(Widen(buffer));
        }
    }
}

/* ===================================================================
 * Formatting helpers
 * =================================================================== */

std::wstring MainWindow::FormatNumber(double value)
{
    if (std::isnan(value) || std::isinf(value)) return L"Error";

    std::wostringstream oss;
    oss << std::setprecision(12) << value;
    std::wstring s = oss.str();
    return s;
}

std::string MainWindow::Narrow(const std::wstring& w)
{
    if (w.empty()) return {};
    int size = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string result(size > 0 ? size - 1 : 0, '\0');
    if (size > 0)
    {
        WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, result.data(), size, nullptr, nullptr);
    }
    return result;
}

std::wstring MainWindow::Widen(const std::string& s)
{
    if (s.empty()) return {};
    int size = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    std::wstring result(size > 0 ? size - 1 : 0, L'\0');
    if (size > 0)
    {
        MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, result.data(), size);
    }
    return result;
}

} // namespace ui
