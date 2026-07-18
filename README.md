# Modular C++ Calculator (CalculatorCore.dll + CalculatorApp.exe)

<div align="center">

![Platform: Windows 10/11](https://img.shields.io/badge/platform-Windows%2010%2F11-0078d4?style=for-the-badge&logo=windows&logoColor=white)
![Language: C++17](https://img.shields.io/badge/language-C%2B%2B17-00599C?style=for-the-badge&logo=c%2B%2B&logoColor=white)
![Build: CMake](https://img.shields.io/badge/build-CMake-064F8C?style=for-the-badge&logo=cmake&logoColor=white)
![UI: Win32 + GDI+](https://img.shields.io/badge/UI-Win32%20%2B%20GDI%2B-0078d4?style=for-the-badge&logo=windows&logoColor=white)
![Architecture: DLL + EXE](https://img.shields.io/badge/architecture-DLL%20%2B%20EXE-8a2be2?style=for-the-badge)

**A modular, Windows-native calculator made of two independently buildable
modules.**

</div>

| Module | Type | Responsibility |
|---|---|---|
| **CalculatorCore** | `CalculatorCore.dll` | All math: expression parsing, arithmetic, scientific functions, memory (M+/M-/MR/MC/MS), calculation history. Pure C API, no UI code. |
| **CalculatorApp** | `CalculatorApp.exe` | Win32 + GDI+ desktop UI: dark, rounded, "Windows 11 style" keypad, live expression display, sliding history panel, keyboard input. Contains **no math logic** — it only calls into the DLL. |

The split means you can update the math engine (fix a bug, add a function,
optimize performance) by shipping a new `CalculatorCore.dll` **without
recompiling or even closing** `CalculatorApp.exe` — the UI simply calls
whatever exported functions the DLL on disk provides.

---

## Table of contents

1. [Project structure](#project-structure)
2. [Architecture](#architecture)
3. [Sequence diagram — evaluating an expression](#sequence-diagram--evaluating-an-expression)
4. [Flow diagram — button press to screen update](#flow-diagram--button-press-to-screen-update)
5. [Public C API (`CalculatorCore.h`)](#public-c-api-calculatorcoreh)
6. [Requirements](#requirements)
7. [Build & setup](#build--setup)
8. [Running the app](#running-the-app)
9. [User manual](#user-manual)
10. [Keypad layout](#keypad-layout)
11. [Error codes](#error-codes)
12. [Extending the project](#extending-the-project)
13. [Troubleshooting](#troubleshooting)

---

## Project structure

```
Calculator/
├── CMakeLists.txt                 # Top-level build (adds core/ and ui/)
├── README.md                      # This file
├── scripts/
│   ├── build_msvc.bat             # One-shot build with Visual Studio's MSVC
│   └── build_mingw.bat            # One-shot build with MinGW-w64
├── core/                          # ---- CalculatorCore.dll ----
│   ├── CMakeLists.txt
│   ├── include/
│   │   └── CalculatorCore.h       # PUBLIC C ABI — the only file a consumer needs
│   └── src/
│       ├── CalculatorCore.cpp     # Exported functions; translates C++ exceptions -> error codes
│       ├── ExpressionParser.h/.cpp# Recursive-descent parser + evaluator
│       └── CalcSession.h/.cpp     # Per-handle state: memory register + history
└── ui/                             # ---- CalculatorApp.exe ----
    ├── CMakeLists.txt
    ├── include/
    │   ├── Theme.h                # Colors, fonts, metrics (the "skin")
    │   ├── ButtonControl.h        # Button model + CalcCommand enum
    │   ├── GdiPlusRenderer.h      # Rounded-rect / text drawing helpers
    │   ├── CoreLoader.h           # Dynamic loader for CalculatorCore.dll
    │   └── MainWindow.h           # The window + state machine
    ├── src/
    │   ├── main.cpp               # wWinMain entry point
    │   ├── MainWindow.cpp
    │   ├── GdiPlusRenderer.cpp
    │   └── CoreLoader.cpp
    └── resources/
        ├── resource.h
        ├── resource.rc            # Embeds manifest + version info
        └── app.manifest           # Visual styles + Per-Monitor-V2 DPI awareness
```

---

## Architecture

```mermaid
flowchart TB
    subgraph EXE["CalculatorApp.exe  (Win32 + GDI+ UI)"]
        MW[MainWindow<br/>state machine + owner-drawn keypad]
        GR[GdiPlusRenderer<br/>rounded buttons, display, history panel]
        CL[CoreLoader<br/>LoadLibrary / GetProcAddress]
        MW --> GR
        MW --> CL
    end

    subgraph DLL["CalculatorCore.dll  (math engine)"]
        API[CalculatorCore.cpp<br/>exported C API, exception -> error code]
        EP[ExpressionParser<br/>recursive-descent parser + evaluator]
        SESS[CalcSession<br/>memory + history per handle]
        API --> EP
        API --> SESS
    end

    CL == "LoadLibrary CalculatorCore.dll / GetProcAddress" ==> API

    style EXE fill:#1e1e1f,color:#fff,stroke:#0078d4
    style DLL fill:#25252f,color:#fff,stroke:#8a2be2
```

**Key design decisions**

- **Opaque handle (`CalcHandle`)** — the DLL never exposes a C++ class
  across the boundary. `Calc_Create()` returns a `void*`; internally it
  points to a `calc_core::CalcSession`. This keeps the ABI stable even if
  the internal C++ implementation changes completely.
- **No exceptions cross the DLL boundary** — `ExpressionParser` throws
  `calc_core::CalcException` internally; every exported function in
  `CalculatorCore.cpp` catches it and returns a `CalcError` code instead.
  A C++ exception must never propagate into a different module/compiler's
  runtime (undefined behavior), so this boundary is enforced at every
  single exported function.
- **Dynamic loading, not static linking** — `CoreLoader` calls
  `LoadLibraryW` + `GetProcAddress` for every function instead of linking
  against `CalculatorCore.lib` at build time. This is what makes the two
  modules genuinely independent: you can rebuild/replace
  `CalculatorCore.dll` alone and `CalculatorApp.exe` will pick it up on
  next launch, as long as the exported names/signatures match.
- **Owner-drawn UI** — the keypad is not made of real `BUTTON` window
  controls; `MainWindow` tracks button rectangles + hover/press state
  itself and paints everything with GDI+ each frame into an off-screen
  bitmap, then blits it in one `BitBlt` (double buffering → no flicker).
  This is what allows rounded corners, custom hover colors, and a
  Windows-11-style dark theme.

---

## Sequence diagram — evaluating an expression

Example: user types `12 + 3 * 2` and presses `=`.

```mermaid
sequenceDiagram
    actor User
    participant UI as MainWindow (EXE)
    participant Loader as CoreLoader (EXE)
    participant DLL as CalculatorCore.dll
    participant Parser as ExpressionParser
    participant Session as CalcSession

    User->>UI: Click "1","2","+","3","*","2"
    UI->>UI: AppendToken() builds "12+3*2"
    User->>UI: Click "="
    UI->>Loader: Evaluate(handle, "12+3*2", &errorCode)
    Loader->>DLL: Calc_Evaluate(handle, expr, &err)
    DLL->>DLL: IsValidHandle(handle)?
    DLL->>Parser: ExpressionParser::Evaluate("12+3*2")
    Parser->>Parser: Recursive-descent parse<br/>(+ then * respecting precedence)
    Parser-->>DLL: 18.0
    DLL->>Session: PushHistory("12+3*2", 18.0)
    DLL-->>Loader: return 18.0, errorCode = CALC_OK
    Loader-->>UI: 18.0
    UI->>UI: FormatNumber(18.0) -> "18"<br/>topLine = "12+3*2 ="
    UI->>UI: RefreshHistoryCache() (re-reads history from DLL)
    UI-->>User: Repaint: big "18", small "12+3*2 ="
```

On a **domain error** (e.g. `sqrt(-1)`), the same path diverges after the
parser throws: `CalculatorCore.cpp` catches the `CalcException`, sets
`errorCode = CALC_ERR_DOMAIN`, and `MainWindow` shows `Error` plus the
message from `Calc_GetErrorMessage()` instead of updating the result.

---

## Flow diagram — button press to screen update

```mermaid
flowchart TD
    A[WM_LBUTTONDOWN / WM_LBUTTONUP] --> B{Hit-test against<br/>m_buttons rectangles}
    B -- no button hit --> Z[Ignore]
    B -- button hit --> C[MainWindow::Execute command]

    C --> D{Command type}
    D -- Digit operator function --> E[AppendToken<br/>appends text to m_typedExpression]
    D -- Backspace --> F[Pop last character]
    D -- Clear or ClearEntry --> G[Reset buffer + error state]
    D -- Toggle negate --> H[ToggleNegate<br/>wraps buffer in negate parens]
    D -- Memory store add sub --> I[CurrentDisplayValue<br/>silently evaluates buffer via DLL]
    D -- Memory recall --> J[Calc_MemoryRecall then AppendToken]
    D -- Equals --> K[EvaluateExpression<br/>Calc_Evaluate via DLL]

    E --> P[InvalidateRect]
    F --> P
    G --> P
    H --> P
    I --> P
    J --> P
    K --> L{errorCode == CALC_OK?}
    L -- yes --> M[topLine = expr + equals<br/>buffer = FormatNumber result]
    L -- no --> N[hasError = true<br/>errorText = Calc_GetErrorMessage]
    M --> O[RefreshHistoryCache]
    N --> P
    O --> P

    P --> Q[WM_PAINT]
    Q --> R[Graphics on memory DC]
    R --> S[GdiPlusRenderer DrawDisplay DrawButton DrawHistoryPanel]
    S --> T[BitBlt memory DC to screen DC]
```

---

## Public C API (`CalculatorCore.h`)

All functions use `__cdecl` and are exported with C linkage, so the DLL
can be consumed from C, C++, C#/P-Invoke, Python `ctypes`, Rust, etc. —
not just from the bundled UI.

```c
CalcHandle Calc_Create(void);
void       Calc_Destroy(CalcHandle handle);

double Calc_Evaluate(CalcHandle handle, const char* expression, int* outErrorCode);
double Calc_BinaryOp (CalcHandle handle, double a, double b, CalcOp op, int* outErrorCode);
double Calc_UnaryOp  (CalcHandle handle, const char* funcName, double value, int* outErrorCode);

void   Calc_MemoryAdd(CalcHandle handle, double value);
void   Calc_MemorySubtract(CalcHandle handle, double value);
void   Calc_MemoryStore(CalcHandle handle, double value);
double Calc_MemoryRecall(CalcHandle handle);
void   Calc_MemoryClear(CalcHandle handle);
int    Calc_MemoryHasValue(CalcHandle handle);

int  Calc_GetHistoryCount(CalcHandle handle);
int  Calc_GetHistoryItem(CalcHandle handle, int index, char* buffer, int bufferSize);
void Calc_ClearHistory(CalcHandle handle);

const char* Calc_GetVersion(void);
const char* Calc_GetErrorMessage(int errorCode);
```

**Supported expression grammar** (`Calc_Evaluate`): `+ - * / % ^`,
parentheses, unary `-`/`+`, and functions `sqrt() sin() cos() tan()
log() ln() abs() fact()`, plus constants `pi` and `e`. Trig functions
take degrees. Operator precedence (low → high): `+ -`, then `* / %`,
then `^` (right-associative), then unary sign, then primary
(numbers/parens/functions).

---

## Requirements

- **Windows 10 or 11** (the UI uses Win32 + GDI+, which ship with Windows).
- **CMake ≥ 3.16**.
- A C++17 compiler, either:
  - **Visual Studio 2022** (Desktop development with C++ workload), or
  - **MinGW-w64** (e.g. via [MSYS2](https://www.msys2.org/) or
    [WinLibs](https://winlibs.com/)).
- No third-party libraries — only the Windows SDK (`gdiplus`, `gdi32`,
  `user32`, `comctl32`).

---

## Build & setup

### Option A — Visual Studio (recommended)

1. Open a **"Developer Command Prompt for VS 2022"**.
2. From the project root:
   ```bat
   scripts\build_msvc.bat
   ```
3. Output appears in `build\bin\Release\`:
   - `CalculatorApp.exe`
   - `CalculatorCore.dll`

   (The build script's `POST_BUILD` step already copies the DLL next to
   the EXE — see `ui/CMakeLists.txt`.)

Alternatively, open the folder directly in Visual Studio
(**File → Open → Folder…**); VS's built-in CMake support will configure
and let you build/debug with `F5` directly, with `CalculatorApp` set as
the startup project.

### Option B — MinGW-w64 (no Visual Studio needed)

1. Install [MSYS2](https://www.msys2.org/), then from an MSYS2 MinGW64
   shell:
   ```bash
   pacman -S mingw-w64-x86_64-toolchain mingw-w64-x86_64-cmake
   ```
2. From the project root (in a shell that has `g++`/`cmake` on PATH):
   ```bat
   scripts\build_mingw.bat
   ```
3. Output appears in `build-mingw\bin\`.

### Option C — Manual CMake

```bat
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

### Copying/distributing the app

Everything the app needs is two files. To move it to another Windows
machine, just copy the whole output folder:

```
CalculatorApp.exe
CalculatorCore.dll
```

Both must stay **in the same folder** — `CoreLoader` looks for
`CalculatorCore.dll` next to the running `.exe` first (see
`CoreLoader::Load()`).

---

## Running the app

Double-click `CalculatorApp.exe`. If `CalculatorCore.dll` is missing or
one of its expected exports can't be resolved, a message box explains
the problem instead of crashing, and a red banner appears under the
display as a reminder.

---

## User manual

### Basic usage

1. Type a calculation using the keypad **or your keyboard**
   (digits, `+ - * / ^ % ( )`, `Enter` for `=`, `Backspace`, `Esc`/`Del`
   to clear).
2. The **top line** (small, grey) shows the expression once you've
   evaluated it, e.g. `12 + 3 * 2 =`.
3. The **bottom line** (large, white) shows what you're typing, or the
   result after `=`.
4. Press `=` again (or type more) to keep chaining from the last result.

### Scientific functions

Press `sin`, `cos`, `tan`, `√` (sqrt), `x²`, or `^` — these insert the
function opening text (e.g. `sin(`) into the expression; type the value
and close the parenthesis yourself (or just press `=`, unmatched
parentheses are reported as a syntax error so you'll notice immediately).

- `sin`, `cos`, `tan` — degrees.
- `x²` appends `^2` after a number, e.g. `5` → `5^2` → `=` → `25`.
- `%` is the **modulo** operator (remainder), e.g. `10 % 3 = 1`.

### Memory

| Button | Action |
|---|---|
| `MS` | Store the current display value into memory |
| `M+` | Add the current display value to memory |
| `M-` | Subtract the current display value from memory |
| `MR` | Recall memory and insert it into the expression |
| `MC` | Clear memory |

An `M` indicator appears on the small line whenever memory holds a
non-zero/stored value.

### History panel

The right-hand panel lists every successful calculation (`expr = result`),
most recent first. It's kept in the DLL (`Calc_GetHistoryCount` /
`Calc_GetHistoryItem`), so it reflects exactly what the math engine has
computed for this session.

### Clearing

- `C` — clears the entire expression.
- `CE` — also clears the entire current entry (kept as a separate button
  for muscle memory / future per-token clearing; currently equivalent to `C`).
- `⌫` (Backspace) — deletes the last character.
- Typing again after an error automatically clears the error state.

### Keyboard shortcuts

| Key | Action |
|---|---|
| `0`-`9`, `.` | Digit / decimal point |
| `+ - * / ^ % ( )` | Operators / parentheses |
| `Enter` | `=` |
| `Backspace` | Delete last character |
| `Esc` / `Delete` | Clear all |

---

## Keypad layout

```
┌─────────────────────────────────────────────┐
│  (small)  12 + 3 * 2 =                       │  <- expression / memory indicator
│  (large)              18                     │  <- live input / result
├─────────────────────────────────────────────┤
│  MC   │  MR   │  M+   │  M-   │  MS          │
│  sin  │  cos  │  tan  │  (    │  )           │
│  √    │  x²   │  ^    │  %    │  ⌫           │
│  C    │  7    │  8    │  9    │  ÷           │
│  CE   │  4    │  5    │  6    │  ×           │
│  +/-  │  1    │  2    │  3    │  −           │
│    0 (wide)   │  .    │    =  (accent, wide)  │
└─────────────────────────────────────────────┘
```

---

## Error codes

| Code | Name | Meaning |
|---|---|---|
| 0 | `CALC_OK` | No error |
| 1 | `CALC_ERR_INVALID_HANDLE` | The `CalcHandle` passed in is not a live handle |
| 2 | `CALC_ERR_SYNTAX` | Malformed expression (bad characters, unmatched parens, unknown identifier, ...) |
| 3 | `CALC_ERR_DIV_BY_ZERO` | Division or modulo by zero |
| 4 | `CALC_ERR_DOMAIN` | Value outside a function's valid domain (e.g. `sqrt(-1)`, `log(0)`, negative factorial) |
| 5 | `CALC_ERR_OVERFLOW` | Result is `NaN`/`Inf`, or a factorial argument too large |
| 6 | `CALC_ERR_BUFFER_TOO_SMALL` | Caller-provided buffer too small for `Calc_GetHistoryItem` |

Use `Calc_GetErrorMessage(code)` to get a human-readable string for any
of these.

---

## Extending the project

- **Add a new math function** — implement it in
  `ExpressionParser::ApplyFunction()` (core/src/ExpressionParser.cpp),
  then add a keypad button in `kButtonDefs` (ui/src/MainWindow.cpp) that
  appends `"yourfunc("` via `AppendToken`.
- **Re-skin the UI** — everything visual is centralized in
  `ui/include/Theme.h`; change a color/metric there and rebuild.
- **Consume the DLL from another language** — since the API is plain C,
  you can P/Invoke it from C# (`[DllImport("CalculatorCore.dll")]`) or
  load it with Python's `ctypes.CDLL("CalculatorCore.dll")` using the
  same function names/signatures listed above.
- **Unit-test the core in isolation** — `CalculatorCore.dll` has zero UI
  dependencies, so it can be loaded and tested headlessly (console app,
  Google Test, ctypes script, etc.) independent of the GUI.

---

## Troubleshooting

| Problem | Fix |
|---|---|
| "CalculatorCore.dll not found" message box on launch | Make sure `CalculatorCore.dll` is in the **same folder** as `CalculatorApp.exe`. The CMake build copies it there automatically. |
| Build fails with "M_PI is not defined" | Make sure you're building the provided `CMakeLists.txt` as-is — `_USE_MATH_DEFINES` is already set in `ExpressionParser.cpp` for MSVC. |
| Blurry text/buttons on a high-DPI monitor | Confirm `resources/app.manifest` was embedded (check the build log for `resource.rc`); it declares Per-Monitor-V2 DPI awareness. |
| `cmake` or `cl`/`g++` not found | Run from a "Developer Command Prompt for VS" (MSVC) or an MSYS2 MinGW64 shell (MinGW), so the compiler and CMake are on `PATH`. |
| Want a custom taskbar icon | Add an `.ico` file under `ui/resources/`, add an `IDI_APP_ICON ICON "yourfile.ico"` line to `resource.rc`, and rebuild. |

---
