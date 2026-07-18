#include "CoreLoader.h"
#include <cstring>

namespace ui
{

CoreLoader::~CoreLoader()
{
    if (m_module) FreeLibrary(m_module);
}

template <typename T>
bool CoreLoader::Resolve(T& fnPtr, const char* name)
{
    fnPtr = reinterpret_cast<T>(GetProcAddress(m_module, name));
    if (!fnPtr)
    {
        wsprintfW(m_lastError, L"Missing export: %hs", name);
        return false;
    }
    return true;
}

bool CoreLoader::Load()
{
    // Resolve relative to the running executable so CalculatorCore.dll
    // is found next to CalculatorApp.exe regardless of the current
    // working directory the app was launched from.
    wchar_t exePath[MAX_PATH];
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    wchar_t* lastSlash = wcsrchr(exePath, L'\\');
    if (lastSlash) *(lastSlash + 1) = L'\0';

    wchar_t dllPath[MAX_PATH];
    wsprintfW(dllPath, L"%sCalculatorCore.dll", exePath);

    m_module = LoadLibraryW(dllPath);
    if (!m_module)
    {
        // Fall back to default search order (PATH, system dirs, etc.)
        m_module = LoadLibraryW(L"CalculatorCore.dll");
    }
    if (!m_module)
    {
        wcscpy_s(m_lastError, L"Could not find CalculatorCore.dll");
        return false;
    }

    bool ok = true;
    ok &= Resolve(m_create, "Calc_Create");
    ok &= Resolve(m_destroy, "Calc_Destroy");
    ok &= Resolve(m_evaluate, "Calc_Evaluate");
    ok &= Resolve(m_binaryOp, "Calc_BinaryOp");
    ok &= Resolve(m_unaryOp, "Calc_UnaryOp");
    ok &= Resolve(m_memoryAdd, "Calc_MemoryAdd");
    ok &= Resolve(m_memorySubtract, "Calc_MemorySubtract");
    ok &= Resolve(m_memoryStore, "Calc_MemoryStore");
    ok &= Resolve(m_memoryRecall, "Calc_MemoryRecall");
    ok &= Resolve(m_memoryClear, "Calc_MemoryClear");
    ok &= Resolve(m_memoryHasValue, "Calc_MemoryHasValue");
    ok &= Resolve(m_getHistoryCount, "Calc_GetHistoryCount");
    ok &= Resolve(m_getHistoryItem, "Calc_GetHistoryItem");
    ok &= Resolve(m_clearHistory, "Calc_ClearHistory");
    ok &= Resolve(m_getVersion, "Calc_GetVersion");
    ok &= Resolve(m_getErrorMessage, "Calc_GetErrorMessage");

    if (!ok)
    {
        FreeLibrary(m_module);
        m_module = nullptr;
        return false;
    }
    return true;
}

CalcHandle CoreLoader::Create() { return m_create(); }
void CoreLoader::Destroy(CalcHandle h) { m_destroy(h); }
double CoreLoader::Evaluate(CalcHandle h, const char* expr, int* err) { return m_evaluate(h, expr, err); }
double CoreLoader::BinaryOp(CalcHandle h, double a, double b, CalcOp op, int* err) { return m_binaryOp(h, a, b, op, err); }
double CoreLoader::UnaryOp(CalcHandle h, const char* fn, double v, int* err) { return m_unaryOp(h, fn, v, err); }
void CoreLoader::MemoryAdd(CalcHandle h, double v) { m_memoryAdd(h, v); }
void CoreLoader::MemorySubtract(CalcHandle h, double v) { m_memorySubtract(h, v); }
void CoreLoader::MemoryStore(CalcHandle h, double v) { m_memoryStore(h, v); }
double CoreLoader::MemoryRecall(CalcHandle h) { return m_memoryRecall(h); }
void CoreLoader::MemoryClear(CalcHandle h) { m_memoryClear(h); }
int CoreLoader::MemoryHasValue(CalcHandle h) { return m_memoryHasValue(h); }
int CoreLoader::GetHistoryCount(CalcHandle h) { return m_getHistoryCount(h); }
int CoreLoader::GetHistoryItem(CalcHandle h, int index, char* buf, int size) { return m_getHistoryItem(h, index, buf, size); }
void CoreLoader::ClearHistory(CalcHandle h) { m_clearHistory(h); }
const char* CoreLoader::GetVersion() { return m_getVersion(); }
const char* CoreLoader::GetErrorMessage(int code) { return m_getErrorMessage(code); }

} // namespace ui
