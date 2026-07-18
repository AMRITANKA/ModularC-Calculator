/**
 * CalcSession.h
 * -------------
 * Internal per-handle state: memory register + calculation history.
 * One instance of CalcSession is what a CalcHandle actually points to.
 */

#ifndef CALC_SESSION_H
#define CALC_SESSION_H

#include <string>
#include <vector>

namespace calc_core
{

class CalcSession
{
public:
    CalcSession() : m_memory(0.0), m_hasMemory(false) {}

    // Memory
    void MemoryAdd(double v)      { m_memory += v; m_hasMemory = true; }
    void MemorySubtract(double v) { m_memory -= v; m_hasMemory = true; }
    void MemoryStore(double v)    { m_memory = v;  m_hasMemory = true; }
    double MemoryRecall() const   { return m_memory; }
    void MemoryClear()            { m_memory = 0.0; m_hasMemory = false; }
    bool MemoryHasValue() const   { return m_hasMemory; }

    // History
    void PushHistory(const std::string& expression, double result);
    int HistoryCount() const { return static_cast<int>(m_history.size()); }
    const std::string& HistoryItem(int index) const { return m_history[index]; }
    void ClearHistory() { m_history.clear(); }

private:
    static const size_t kMaxHistory = 200;

    double m_memory;
    bool m_hasMemory;
    std::vector<std::string> m_history;
};

} // namespace calc_core

#endif // CALC_SESSION_H
