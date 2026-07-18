/**
 * CalculatorCore.h
 * -----------------
 * Public C ABI for CalculatorCore.dll
 *
 * This header is the ONLY contract between the DLL and any consumer
 * (the bundled CalculatorApp.exe, or any other host application, any
 * language that can P/Invoke a C DLL, etc).
 *
 * Design goals:
 *  - Pure C linkage (extern "C") so the DLL can be consumed from C,
 *    C++, C#, Python (ctypes), Rust, Delphi, etc.
 *  - Opaque handle (CalcHandle) so internal C++ classes never cross
 *    the DLL boundary (keeps the ABI stable even if internals change).
 *  - No exceptions, no STL types, no C++ classes in the signatures.
 */

#ifndef CALCULATOR_CORE_H
#define CALCULATOR_CORE_H

#if defined(_WIN32)
  #if defined(CALCULATOR_CORE_EXPORTS)
    #define CALC_API __declspec(dllexport)
  #else
    #define CALC_API __declspec(dllimport)
  #endif
  #define CALC_CALL __cdecl
#else
  #define CALC_API
  #define CALC_CALL
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* Opaque handle to one calculator "session" (state + memory + history). */
typedef void* CalcHandle;

/* Error codes returned via the outErrorCode out-parameter. */
typedef enum CalcError
{
    CALC_OK                = 0,
    CALC_ERR_INVALID_HANDLE = 1,
    CALC_ERR_SYNTAX         = 2,
    CALC_ERR_DIV_BY_ZERO    = 3,
    CALC_ERR_DOMAIN         = 4,   /* e.g. sqrt(-1), log(0) */
    CALC_ERR_OVERFLOW       = 5,
    CALC_ERR_BUFFER_TOO_SMALL = 6
} CalcError;

/* Binary operators for Calc_BinaryOp(). */
typedef enum CalcOp
{
    CALC_OP_ADD = 0,
    CALC_OP_SUB = 1,
    CALC_OP_MUL = 2,
    CALC_OP_DIV = 3,
    CALC_OP_POW = 4,
    CALC_OP_MOD = 5
} CalcOp;

/* ---------------------------------------------------------------------
 * Lifecycle
 * ------------------------------------------------------------------- */

/* Creates a new calculator session. Returns NULL on allocation failure. */
CALC_API CalcHandle CALC_CALL Calc_Create(void);

/* Destroys a session created with Calc_Create(). Safe to call with NULL. */
CALC_API void CALC_CALL Calc_Destroy(CalcHandle handle);

/* ---------------------------------------------------------------------
 * Evaluation
 * ------------------------------------------------------------------- */

/**
 * Evaluates a full infix expression, e.g. "12 + 3 * (2 - 8) / 4".
 * Supports: + - * / % ^ (power), unary minus, parentheses,
 * and functions: sqrt(x) sin(x) cos(x) tan(x) log(x) ln(x) abs(x) fact(x)
 * Angles for sin/cos/tan are in degrees.
 *
 * Returns the result. On error, *outErrorCode is set to a non-zero
 * CalcError and the return value is 0.0.
 */
CALC_API double CALC_CALL Calc_Evaluate(CalcHandle handle,
                                         const char* expression,
                                         int* outErrorCode);

/* Simple two-operand operation (used by the classic button-driven UI). */
CALC_API double CALC_CALL Calc_BinaryOp(CalcHandle handle,
                                         double a,
                                         double b,
                                         CalcOp op,
                                         int* outErrorCode);

/* Unary/scientific single-argument functions. funcName is case-insensitive:
 * "sqrt","sin","cos","tan","log","ln","abs","fact","square","inverse","neg" */
CALC_API double CALC_CALL Calc_UnaryOp(CalcHandle handle,
                                        const char* funcName,
                                        double value,
                                        int* outErrorCode);

/* ---------------------------------------------------------------------
 * Memory (M+ / M- / MR / MC / MS)
 * ------------------------------------------------------------------- */

CALC_API void   CALC_CALL Calc_MemoryAdd(CalcHandle handle, double value);
CALC_API void   CALC_CALL Calc_MemorySubtract(CalcHandle handle, double value);
CALC_API void   CALC_CALL Calc_MemoryStore(CalcHandle handle, double value);
CALC_API double CALC_CALL Calc_MemoryRecall(CalcHandle handle);
CALC_API void   CALC_CALL Calc_MemoryClear(CalcHandle handle);
CALC_API int    CALC_CALL Calc_MemoryHasValue(CalcHandle handle); /* 0/1 */

/* ---------------------------------------------------------------------
 * History
 * ------------------------------------------------------------------- */

CALC_API int  CALC_CALL Calc_GetHistoryCount(CalcHandle handle);

/* Copies the (index)-th history entry ("expr = result") into buffer.
 * Returns 1 on success, 0 if index is out of range or buffer too small. */
CALC_API int  CALC_CALL Calc_GetHistoryItem(CalcHandle handle,
                                             int index,
                                             char* buffer,
                                             int bufferSize);

CALC_API void CALC_CALL Calc_ClearHistory(CalcHandle handle);

/* ---------------------------------------------------------------------
 * Misc
 * ------------------------------------------------------------------- */

/* Returns a static, null-terminated version string owned by the DLL. */
CALC_API const char* CALC_CALL Calc_GetVersion(void);

/* Human readable message for a CalcError code (static string). */
CALC_API const char* CALC_CALL Calc_GetErrorMessage(int errorCode);

#ifdef __cplusplus
}
#endif

#endif /* CALCULATOR_CORE_H */
