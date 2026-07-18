#include "CalcSession.h"
#include <sstream>
#include <iomanip>

namespace calc_core
{

void CalcSession::PushHistory(const std::string& expression, double result)
{
    std::ostringstream oss;
    oss << expression << " = " << std::setprecision(12) << result;

    if (m_history.size() >= kMaxHistory)
    {
        m_history.erase(m_history.begin()); // drop oldest
    }
    m_history.push_back(oss.str());
}

} // namespace calc_core
