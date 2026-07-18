/**
 * ExpressionParser.h
 * ------------------
 * Internal-only component (not exported across the DLL boundary).
 * Parses and evaluates infix math expressions using the Shunting-Yard
 * algorithm (Dijkstra) to produce Reverse Polish Notation, then
 * evaluates the RPN on a numeric stack.
 *
 * Supported grammar:
 *   expr       := term (('+' | '-') term)*
 *   term       := factor (('*' | '/' | '%') factor)*
 *   factor     := unary ('^' unary)*      // right-assoc handled by parser
 *   unary      := ('-' | '+')? primary
 *   primary    := NUMBER | '(' expr ')' | FUNCTION '(' expr ')'
 *   FUNCTION   := sqrt | sin | cos | tan | log | ln | abs | fact
 */

#ifndef EXPRESSION_PARSER_H
#define EXPRESSION_PARSER_H

#include <string>
#include <stdexcept>

namespace calc_core
{

/* Thrown internally, always caught at the DLL boundary in CalculatorCore.cpp
 * and translated into a CalcError code -- never crosses the DLL boundary. */
class CalcException : public std::runtime_error
{
public:
    enum class Kind { Syntax, DivByZero, Domain, Overflow };

    CalcException(Kind kind, const std::string& message)
        : std::runtime_error(message), m_kind(kind) {}

    Kind kind() const { return m_kind; }

private:
    Kind m_kind;
};

class ExpressionParser
{
public:
    /* Evaluates a full infix expression string and returns the result.
     * Throws CalcException on any parse/eval error. */
    static double Evaluate(const std::string& expression);

private:
    explicit ExpressionParser(const std::string& expression);

    double ParseExpression();   // + -
    double ParseTerm();         // * / %
    double ParsePower();        // ^ (right-assoc)
    double ParseUnary();        // unary + / -
    double ParsePrimary();      // number, '(' expr ')', function(expr)

    void SkipWhitespace();
    char Peek() const;
    char Advance();
    bool Match(char expected);
    [[noreturn]] void Fail(const std::string& message) const;

    std::string ParseIdentifier();
    double ParseNumber();
    double ApplyFunction(const std::string& name, double arg);

    const std::string m_expr;
    size_t m_pos;
};

} // namespace calc_core

#endif // EXPRESSION_PARSER_H
