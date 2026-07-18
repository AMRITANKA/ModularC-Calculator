/**
 * CalculatorCore.cpp
 * ------------------
 * Implements the public C API declared in CalculatorCore.h.
 * This is the ONLY file that is allowed to sit "on the DLL boundary":
 * every exported function here catches all internal C++ exceptions and
 * converts them to CalcError codes, and validates the opaque handle
 * before touching it. No C++ exception must ever escape across the
 * DLL boundary into a calling module.
 */

#define CALCULATOR_CORE_EXPORTS
#include "CalculatorCore.h"
#include "ExpressionParser.h"
#include "CalcSession.h"

#include <cstring>
#include <cstdio>
#include <cmath>
#include <string>
#include <mutex>
#include <unordered_set>

using calc_core::CalcSession;
using calc_core::ExpressionParser;
using calc_core::CalcException;

namespace
{
    /* Track which raw pointers are currently valid handles, so a caller
     * passing a stale/garbage pointer fails safely (CALC_ERR_INVALID_HANDLE)
     * instead of crashing the host process. */
    std::mutex g_registryMutex;
    std::unordered_set<void*> g_liveHandles;

    bool IsValidHandle(CalcHandle h)
    {
        std::lock_guard<std::mutex> lock(g_registryMutex);
        return h != nullptr && g_liveHandles.count(h) != 0;
    }

    CalcSession* AsSession(CalcHandle h)
    {
        return static_cast<CalcSession*>(h);
    }

    CalcError TranslateException(const CalcException& ex)
    {
        switch (ex.kind())
        {
            case CalcException::Kind::Syntax:    return CALC_ERR_SYNTAX;
            case CalcException::Kind::DivByZero: return CALC_ERR_DIV_BY_ZERO;
            case CalcException::Kind::Domain:    return CALC_ERR_DOMAIN;
            case CalcException::Kind::Overflow:  return CALC_ERR_OVERFLOW;
        }
        return CALC_ERR_SYNTAX;
    }

    void SetError(int* out, CalcError code)
    {
        if (out) *out = static_cast<int>(code);
    }
}

/* ===================================================================
 * Lifecycle
 * =================================================================== */

CALC_API CalcHandle CALC_CALL Calc_Create(void)
{
    try
    {
        CalcSession* session = new CalcSession();
        std::lock_guard<std::mutex> lock(g_registryMutex);
        g_liveHandles.insert(session);
        return session;
    }
    catch (...)
    {
        return nullptr;
    }
}

CALC_API void CALC_CALL Calc_Destroy(CalcHandle handle)
{
    if (!IsValidHandle(handle)) return;
    {
        std::lock_guard<std::mutex> lock(g_registryMutex);
        g_liveHandles.erase(handle);
    }
    delete AsSession(handle);
}

/* ===================================================================
 * Evaluation
 * =================================================================== */

CALC_API double CALC_CALL Calc_Evaluate(CalcHandle handle,
                                         const char* expression,
                                         int* outErrorCode)
{
    SetError(outErrorCode, CALC_OK);

    if (!IsValidHandle(handle))
    {
        SetError(outErrorCode, CALC_ERR_INVALID_HANDLE);
        return 0.0;
    }
    if (expression == nullptr || expression[0] == '\0')
    {
        SetError(outErrorCode, CALC_ERR_SYNTAX);
        return 0.0;
    }

    try
    {
        double result = ExpressionParser::Evaluate(expression);
        if (std::isnan(result) || std::isinf(result))
        {
            SetError(outErrorCode, CALC_ERR_OVERFLOW);
            return 0.0;
        }
        AsSession(handle)->PushHistory(expression, result);
        return result;
    }
    catch (const CalcException& ex)
    {
        SetError(outErrorCode, TranslateException(ex));
        return 0.0;
    }
    catch (...)
    {
        SetError(outErrorCode, CALC_ERR_SYNTAX);
        return 0.0;
    }
}

CALC_API double CALC_CALL Calc_BinaryOp(CalcHandle handle,
                                         double a,
                                         double b,
                                         CalcOp op,
                                         int* outErrorCode)
{
    SetError(outErrorCode, CALC_OK);

    if (!IsValidHandle(handle))
    {
        SetError(outErrorCode, CALC_ERR_INVALID_HANDLE);
        return 0.0;
    }

    double result = 0.0;
    char opSymbol = '?';

    switch (op)
    {
        case CALC_OP_ADD: result = a + b; opSymbol = '+'; break;
        case CALC_OP_SUB: result = a - b; opSymbol = '-'; break;
        case CALC_OP_MUL: result = a * b; opSymbol = '*'; break;
        case CALC_OP_DIV:
            if (b == 0.0) { SetError(outErrorCode, CALC_ERR_DIV_BY_ZERO); return 0.0; }
            result = a / b; opSymbol = '/'; break;
        case CALC_OP_MOD:
            if (b == 0.0) { SetError(outErrorCode, CALC_ERR_DIV_BY_ZERO); return 0.0; }
            result = std::fmod(a, b); opSymbol = '%'; break;
        case CALC_OP_POW:
            result = std::pow(a, b); opSymbol = '^'; break;
        default:
            SetError(outErrorCode, CALC_ERR_SYNTAX);
            return 0.0;
    }

    if (std::isnan(result) || std::isinf(result))
    {
        SetError(outErrorCode, CALC_ERR_OVERFLOW);
        return 0.0;
    }

    char buf[128];
    std::snprintf(buf, sizeof(buf), "%.10g %c %.10g", a, opSymbol, b);
    AsSession(handle)->PushHistory(buf, result);
    return result;
}

CALC_API double CALC_CALL Calc_UnaryOp(CalcHandle handle,
                                        const char* funcName,
                                        double value,
                                        int* outErrorCode)
{
    SetError(outErrorCode, CALC_OK);

    if (!IsValidHandle(handle))
    {
        SetError(outErrorCode, CALC_ERR_INVALID_HANDLE);
        return 0.0;
    }
    if (funcName == nullptr)
    {
        SetError(outErrorCode, CALC_ERR_SYNTAX);
        return 0.0;
    }

    std::string expr = std::string(funcName) + "(" + std::to_string(value) + ")";
    try
    {
        double result = ExpressionParser::Evaluate(expr);
        AsSession(handle)->PushHistory(expr, result);
        return result;
    }
    catch (const CalcException& ex)
    {
        SetError(outErrorCode, TranslateException(ex));
        return 0.0;
    }
    catch (...)
    {
        SetError(outErrorCode, CALC_ERR_SYNTAX);
        return 0.0;
    }
}

/* ===================================================================
 * Memory
 * =================================================================== */

CALC_API void CALC_CALL Calc_MemoryAdd(CalcHandle handle, double value)
{
    if (IsValidHandle(handle)) AsSession(handle)->MemoryAdd(value);
}

CALC_API void CALC_CALL Calc_MemorySubtract(CalcHandle handle, double value)
{
    if (IsValidHandle(handle)) AsSession(handle)->MemorySubtract(value);
}

CALC_API void CALC_CALL Calc_MemoryStore(CalcHandle handle, double value)
{
    if (IsValidHandle(handle)) AsSession(handle)->MemoryStore(value);
}

CALC_API double CALC_CALL Calc_MemoryRecall(CalcHandle handle)
{
    return IsValidHandle(handle) ? AsSession(handle)->MemoryRecall() : 0.0;
}

CALC_API void CALC_CALL Calc_MemoryClear(CalcHandle handle)
{
    if (IsValidHandle(handle)) AsSession(handle)->MemoryClear();
}

CALC_API int CALC_CALL Calc_MemoryHasValue(CalcHandle handle)
{
    return (IsValidHandle(handle) && AsSession(handle)->MemoryHasValue()) ? 1 : 0;
}

/* ===================================================================
 * History
 * =================================================================== */

CALC_API int CALC_CALL Calc_GetHistoryCount(CalcHandle handle)
{
    return IsValidHandle(handle) ? AsSession(handle)->HistoryCount() : 0;
}

CALC_API int CALC_CALL Calc_GetHistoryItem(CalcHandle handle,
                                            int index,
                                            char* buffer,
                                            int bufferSize)
{
    if (!IsValidHandle(handle) || buffer == nullptr || bufferSize <= 0) return 0;

    CalcSession* session = AsSession(handle);
    if (index < 0 || index >= session->HistoryCount()) return 0;

    const std::string& item = session->HistoryItem(index);
    if (static_cast<int>(item.size()) + 1 > bufferSize) return 0;

    std::memcpy(buffer, item.c_str(), item.size() + 1);
    return 1;
}

CALC_API void CALC_CALL Calc_ClearHistory(CalcHandle handle)
{
    if (IsValidHandle(handle)) AsSession(handle)->ClearHistory();
}

/* ===================================================================
 * Misc
 * =================================================================== */

CALC_API const char* CALC_CALL Calc_GetVersion(void)
{
    return "CalculatorCore 1.0.0";
}

CALC_API const char* CALC_CALL Calc_GetErrorMessage(int errorCode)
{
    switch (static_cast<CalcError>(errorCode))
    {
        case CALC_OK:                   return "No error";
        case CALC_ERR_INVALID_HANDLE:   return "Invalid calculator handle";
        case CALC_ERR_SYNTAX:           return "Syntax error in expression";
        case CALC_ERR_DIV_BY_ZERO:      return "Division by zero";
        case CALC_ERR_DOMAIN:           return "Value out of the function's domain";
        case CALC_ERR_OVERFLOW:         return "Numeric overflow";
        case CALC_ERR_BUFFER_TOO_SMALL: return "Provided buffer is too small";
        default:                        return "Unknown error";
    }
}

#if defined(_WIN32)
#include <windows.h>
BOOL APIENTRY DllMain(HMODULE, DWORD reason, LPVOID)
{
    switch (reason)
    {
        case DLL_PROCESS_ATTACH:
        case DLL_THREAD_ATTACH:
        case DLL_THREAD_DETACH:
        case DLL_PROCESS_DETACH:
            break;
    }
    return TRUE;
}
#endif
