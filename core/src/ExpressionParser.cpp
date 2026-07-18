#define _USE_MATH_DEFINES
#include "ExpressionParser.h"
#include <cmath>
#include <cctype>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#ifndef M_E
#define M_E 2.71828182845904523536
#endif

namespace calc_core
{

double ExpressionParser::Evaluate(const std::string& expression)
{
    ExpressionParser parser(expression);
    double result = parser.ParseExpression();
    parser.SkipWhitespace();
    if (parser.m_pos != parser.m_expr.size())
    {
        parser.Fail("Unexpected trailing characters in expression");
    }
    return result;
}

ExpressionParser::ExpressionParser(const std::string& expression)
    : m_expr(expression), m_pos(0)
{
}

void ExpressionParser::SkipWhitespace()
{
    while (m_pos < m_expr.size() && std::isspace(static_cast<unsigned char>(m_expr[m_pos])))
    {
        ++m_pos;
    }
}

char ExpressionParser::Peek() const
{
    return m_pos < m_expr.size() ? m_expr[m_pos] : '\0';
}

char ExpressionParser::Advance()
{
    return m_pos < m_expr.size() ? m_expr[m_pos++] : '\0';
}

bool ExpressionParser::Match(char expected)
{
    SkipWhitespace();
    if (Peek() == expected)
    {
        ++m_pos;
        return true;
    }
    return false;
}

void ExpressionParser::Fail(const std::string& message) const
{
    throw CalcException(CalcException::Kind::Syntax, message);
}

/* expr := term (('+'|'-') term)* */
double ExpressionParser::ParseExpression()
{
    double value = ParseTerm();
    for (;;)
    {
        SkipWhitespace();
        if (Match('+'))
        {
            value += ParseTerm();
        }
        else if (Match('-'))
        {
            value -= ParseTerm();
        }
        else
        {
            break;
        }
    }
    return value;
}

/* term := power (('*'|'/'|'%') power)* */
double ExpressionParser::ParseTerm()
{
    double value = ParsePower();
    for (;;)
    {
        SkipWhitespace();
        if (Match('*'))
        {
            value *= ParsePower();
        }
        else if (Match('/'))
        {
            double rhs = ParsePower();
            if (rhs == 0.0)
            {
                throw CalcException(CalcException::Kind::DivByZero, "Division by zero");
            }
            value /= rhs;
        }
        else if (Match('%'))
        {
            double rhs = ParsePower();
            if (rhs == 0.0)
            {
                throw CalcException(CalcException::Kind::DivByZero, "Modulo by zero");
            }
            value = std::fmod(value, rhs);
        }
        else
        {
            break;
        }
    }
    return value;
}

/* power := unary ('^' power)*   -- right associative */
double ExpressionParser::ParsePower()
{
    double base = ParseUnary();
    SkipWhitespace();
    if (Match('^'))
    {
        double exponent = ParsePower(); // right-assoc via recursion
        double result = std::pow(base, exponent);
        if (std::isnan(result) || std::isinf(result))
        {
            throw CalcException(CalcException::Kind::Domain, "Invalid power operation");
        }
        return result;
    }
    return base;
}

/* unary := ('+'|'-')* primary */
double ExpressionParser::ParseUnary()
{
    SkipWhitespace();
    if (Match('-'))
    {
        return -ParseUnary();
    }
    if (Match('+'))
    {
        return ParseUnary();
    }
    return ParsePrimary();
}

std::string ExpressionParser::ParseIdentifier()
{
    SkipWhitespace();
    size_t start = m_pos;
    while (m_pos < m_expr.size() && std::isalpha(static_cast<unsigned char>(m_expr[m_pos])))
    {
        ++m_pos;
    }
    return m_expr.substr(start, m_pos - start);
}

double ExpressionParser::ParseNumber()
{
    SkipWhitespace();
    size_t start = m_pos;
    while (m_pos < m_expr.size() &&
           (std::isdigit(static_cast<unsigned char>(m_expr[m_pos])) || m_expr[m_pos] == '.'))
    {
        ++m_pos;
    }
    if (start == m_pos)
    {
        Fail("Expected a number");
    }
    try
    {
        return std::stod(m_expr.substr(start, m_pos - start));
    }
    catch (...)
    {
        Fail("Malformed number literal");
    }
    return 0.0; // unreachable
}

double ExpressionParser::ApplyFunction(const std::string& nameIn, double arg)
{
    std::string name = nameIn;
    std::transform(name.begin(), name.end(), name.begin(),
                   [](unsigned char c) { return std::tolower(c); });

    if (name == "sqrt")
    {
        if (arg < 0.0) throw CalcException(CalcException::Kind::Domain, "sqrt of negative number");
        return std::sqrt(arg);
    }
    if (name == "sin") return std::sin(arg * M_PI / 180.0);
    if (name == "cos") return std::cos(arg * M_PI / 180.0);
    if (name == "tan") return std::tan(arg * M_PI / 180.0);
    if (name == "log")
    {
        if (arg <= 0.0) throw CalcException(CalcException::Kind::Domain, "log of non-positive number");
        return std::log10(arg);
    }
    if (name == "ln")
    {
        if (arg <= 0.0) throw CalcException(CalcException::Kind::Domain, "ln of non-positive number");
        return std::log(arg);
    }
    if (name == "abs") return std::fabs(arg);
    if (name == "fact")
    {
        if (arg < 0.0 || arg != std::floor(arg))
        {
            throw CalcException(CalcException::Kind::Domain, "factorial requires a non-negative integer");
        }
        if (arg > 170.0)
        {
            throw CalcException(CalcException::Kind::Overflow, "factorial argument too large");
        }
        double result = 1.0;
        for (int i = 2; i <= static_cast<int>(arg); ++i)
        {
            result *= i;
        }
        return result;
    }

    Fail("Unknown function: " + nameIn);
    return 0.0; // unreachable
}

/* primary := NUMBER | '(' expr ')' | IDENT '(' expr ')' */
double ExpressionParser::ParsePrimary()
{
    SkipWhitespace();
    char c = Peek();

    if (c == '(')
    {
        Advance();
        double value = ParseExpression();
        if (!Match(')'))
        {
            Fail("Expected closing parenthesis ')'");
        }
        return value;
    }

    if (std::isalpha(static_cast<unsigned char>(c)))
    {
        std::string identifier = ParseIdentifier();
        SkipWhitespace();
        if (Peek() == '(')
        {
            Advance();
            double arg = ParseExpression();
            if (!Match(')'))
            {
                Fail("Expected closing parenthesis after function argument");
            }
            return ApplyFunction(identifier, arg);
        }
        // Constants
        std::string lower = identifier;
        std::transform(lower.begin(), lower.end(), lower.begin(),
                        [](unsigned char ch) { return std::tolower(ch); });
        if (lower == "pi") return M_PI;
        if (lower == "e") return M_E;

        Fail("Unknown identifier: " + identifier);
    }

    if (std::isdigit(static_cast<unsigned char>(c)) || c == '.')
    {
        return ParseNumber();
    }

    Fail(std::string("Unexpected character '") + c + "' in expression");
    return 0.0; // unreachable
}

} // namespace calc_core
