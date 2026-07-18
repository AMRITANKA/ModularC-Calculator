/**
 * CoreLoader.h
 * ------------
 * Loads CalculatorCore.dll at runtime with LoadLibrary/GetProcAddress
 * instead of linking against the import (.lib) at build time. This
 * keeps the UI executable fully decoupled from the core module: the
 * DLL can be updated/replaced independently as long as the exported
 * C ABI in CalculatorCore.h is respected (this is the whole point of
 * the modular split between CalculatorCore.dll and CalculatorApp.exe).
 */

#ifndef CORE_LOADER_H
#define CORE_LOADER_H

#include <windows.h>
#include "CalculatorCore.h"

namespace ui
{

class CoreLoader
{
public:
    CoreLoader() = default;
    ~CoreLoader();

    // Loads "CalculatorCore.dll" from the executable's directory.
    // Returns false (and leaves IsLoaded() == false) on any failure.
    bool Load();
    bool IsLoaded() const { return m_module != nullptr; }
    const wchar_t* LastError() const { return m_lastError; }

    // Thin wrappers matching CalculatorCore.h 1:1.
    CalcHandle Create();
    void Destroy(CalcHandle h);
    double Evaluate(CalcHandle h, const char* expr, int* err);
    double BinaryOp(CalcHandle h, double a, double b, CalcOp op, int* err);
    double UnaryOp(CalcHandle h, const char* fn, double v, int* err);
    void MemoryAdd(CalcHandle h, double v);
    void MemorySubtract(CalcHandle h, double v);
    void MemoryStore(CalcHandle h, double v);
    double MemoryRecall(CalcHandle h);
    void MemoryClear(CalcHandle h);
    int MemoryHasValue(CalcHandle h);
    int GetHistoryCount(CalcHandle h);
    int GetHistoryItem(CalcHandle h, int index, char* buf, int size);
    void ClearHistory(CalcHandle h);
    const char* GetVersion();
    const char* GetErrorMessage(int code);

private:
    template <typename T>
    bool Resolve(T& fnPtr, const char* name);

    HMODULE m_module = nullptr;
    wchar_t m_lastError[256] = L"";

    using Fn_Create          = CalcHandle (CALC_CALL*)(void);
    using Fn_Destroy         = void       (CALC_CALL*)(CalcHandle);
    using Fn_Evaluate        = double     (CALC_CALL*)(CalcHandle, const char*, int*);
    using Fn_BinaryOp        = double     (CALC_CALL*)(CalcHandle, double, double, CalcOp, int*);
    using Fn_UnaryOp         = double     (CALC_CALL*)(CalcHandle, const char*, double, int*);
    using Fn_MemoryAdd       = void       (CALC_CALL*)(CalcHandle, double);
    using Fn_MemorySubtract  = void       (CALC_CALL*)(CalcHandle, double);
    using Fn_MemoryStore     = void       (CALC_CALL*)(CalcHandle, double);
    using Fn_MemoryRecall    = double     (CALC_CALL*)(CalcHandle);
    using Fn_MemoryClear     = void       (CALC_CALL*)(CalcHandle);
    using Fn_MemoryHasValue  = int        (CALC_CALL*)(CalcHandle);
    using Fn_GetHistoryCount = int        (CALC_CALL*)(CalcHandle);
    using Fn_GetHistoryItem  = int        (CALC_CALL*)(CalcHandle, int, char*, int);
    using Fn_ClearHistory    = void       (CALC_CALL*)(CalcHandle);
    using Fn_GetVersion      = const char* (CALC_CALL*)(void);
    using Fn_GetErrorMessage = const char* (CALC_CALL*)(int);

    Fn_Create          m_create = nullptr;
    Fn_Destroy         m_destroy = nullptr;
    Fn_Evaluate        m_evaluate = nullptr;
    Fn_BinaryOp        m_binaryOp = nullptr;
    Fn_UnaryOp         m_unaryOp = nullptr;
    Fn_MemoryAdd       m_memoryAdd = nullptr;
    Fn_MemorySubtract  m_memorySubtract = nullptr;
    Fn_MemoryStore     m_memoryStore = nullptr;
    Fn_MemoryRecall    m_memoryRecall = nullptr;
    Fn_MemoryClear     m_memoryClear = nullptr;
    Fn_MemoryHasValue  m_memoryHasValue = nullptr;
    Fn_GetHistoryCount m_getHistoryCount = nullptr;
    Fn_GetHistoryItem  m_getHistoryItem = nullptr;
    Fn_ClearHistory    m_clearHistory = nullptr;
    Fn_GetVersion      m_getVersion = nullptr;
    Fn_GetErrorMessage m_getErrorMessage = nullptr;
};

} // namespace ui

#endif // CORE_LOADER_H
