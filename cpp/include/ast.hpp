#pragma once

#include "token.hpp"
#include "value.hpp"

#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

namespace lox {

struct Expression {
    explicit Expression(std::size_t sourceLine) : line(sourceLine) {}
    virtual ~Expression() = default;

    std::size_t line;
};

using ExpressionPtr = std::unique_ptr<Expression>;

struct LiteralExpression final : Expression {
    LiteralExpression(Value literalValue, std::size_t sourceLine)
        : Expression(sourceLine), value(std::move(literalValue)) {}

    Value value;
};

struct GroupingExpression final : Expression {
    GroupingExpression(ExpressionPtr groupedExpression, std::size_t sourceLine)
        : Expression(sourceLine), expression(std::move(groupedExpression)) {}

    ExpressionPtr expression;
};

struct UnaryExpression final : Expression {
    UnaryExpression(Token operatorToken, ExpressionPtr rightExpression)
        : Expression(operatorToken.line), operatorToken(std::move(operatorToken)),
          right(std::move(rightExpression)) {}

    Token operatorToken;
    ExpressionPtr right;
};

struct BinaryExpression final : Expression {
    BinaryExpression(ExpressionPtr leftExpression, Token operatorToken,
                     ExpressionPtr rightExpression)
        : Expression(operatorToken.line), left(std::move(leftExpression)),
          operatorToken(std::move(operatorToken)), right(std::move(rightExpression)) {}

    ExpressionPtr left;
    Token operatorToken;
    ExpressionPtr right;
};

struct Statement {
    explicit Statement(std::size_t sourceLine) : line(sourceLine) {}
    virtual ~Statement() = default;

    std::size_t line;
};

using StatementPtr = std::unique_ptr<Statement>;

struct ExpressionStatement final : Statement {
    explicit ExpressionStatement(ExpressionPtr statementExpression)
        : Statement(statementExpression->line), expression(std::move(statementExpression)) {}

    ExpressionPtr expression;
};

struct PrintStatement final : Statement {
    PrintStatement(ExpressionPtr printedExpression, std::size_t sourceLine)
        : Statement(sourceLine), expression(std::move(printedExpression)) {}

    ExpressionPtr expression;
};

using Program = std::vector<StatementPtr>;

}
