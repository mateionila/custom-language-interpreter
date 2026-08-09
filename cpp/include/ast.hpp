#pragma once

#include "token.hpp"
#include "value.hpp"

#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

namespace custom_lang {

struct Expression;
struct Statement;

using ExpressionPtr = std::unique_ptr<Expression>;
using StatementPtr = std::unique_ptr<Statement>;

struct Expression {
    explicit Expression(std::size_t sourceLine) : line(sourceLine) {}
    virtual ~Expression() = default;

    std::size_t line;
};

struct Statement {
    explicit Statement(std::size_t sourceLine) : line(sourceLine) {}
    virtual ~Statement() = default;

    std::size_t line;
};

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

struct VariableExpression final : Expression {
    explicit VariableExpression(Token variableName)
        : Expression(variableName.line), name(std::move(variableName)) {}

    Token name;
};

struct AssignExpression final : Expression {
    AssignExpression(Token variableName, ExpressionPtr assignedValue)
        : Expression(variableName.line), name(std::move(variableName)),
          value(std::move(assignedValue)) {}

    Token name;
    ExpressionPtr value;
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

struct LogicalExpression final : Expression {
    LogicalExpression(ExpressionPtr leftExpression, Token operatorToken,
                      ExpressionPtr rightExpression)
        : Expression(operatorToken.line), left(std::move(leftExpression)),
          operatorToken(std::move(operatorToken)), right(std::move(rightExpression)) {}

    ExpressionPtr left;
    Token operatorToken;
    ExpressionPtr right;
};

struct CallExpression final : Expression {
    CallExpression(ExpressionPtr calleeExpression, Token closingParenthesis,
                   std::vector<ExpressionPtr> callArguments)
        : Expression(closingParenthesis.line), callee(std::move(calleeExpression)),
          closingParenthesis(std::move(closingParenthesis)),
          arguments(std::move(callArguments)) {}

    ExpressionPtr callee;
    Token closingParenthesis;
    std::vector<ExpressionPtr> arguments;
};

struct FunctionExpression final : Expression {
    FunctionExpression(std::vector<Token> functionParameters,
                       std::vector<StatementPtr> functionBody, std::size_t sourceLine)
        : Expression(sourceLine), parameters(std::move(functionParameters)),
          body(std::move(functionBody)) {}

    std::vector<Token> parameters;
    std::vector<StatementPtr> body;
};

struct ExpressionStatement final : Statement {
    explicit ExpressionStatement(ExpressionPtr statementExpression)
        : Statement(statementExpression->line), expression(std::move(statementExpression)) {}

    ExpressionPtr expression;
};

struct BlockStatement final : Statement {
    BlockStatement(std::vector<StatementPtr> blockStatements, std::size_t sourceLine)
        : Statement(sourceLine), statements(std::move(blockStatements)) {}

    std::vector<StatementPtr> statements;
};

struct VariableDeclaration final : Statement {
    VariableDeclaration(Token variableName, ExpressionPtr initialValue, bool mutableBinding)
        : Statement(variableName.line), name(std::move(variableName)),
          initializer(std::move(initialValue)), isMutable(mutableBinding) {}

    Token name;
    ExpressionPtr initializer;
    bool isMutable;
};

struct FunctionDeclaration final : Statement {
    FunctionDeclaration(Token functionName, std::vector<Token> functionParameters,
                        std::vector<StatementPtr> functionBody)
        : Statement(functionName.line), name(std::move(functionName)),
          parameters(std::move(functionParameters)), body(std::move(functionBody)) {}

    Token name;
    std::vector<Token> parameters;
    std::vector<StatementPtr> body;
};

struct IfStatement final : Statement {
    IfStatement(ExpressionPtr conditionExpression, StatementPtr thenStatement,
                StatementPtr elseStatement, std::size_t sourceLine)
        : Statement(sourceLine), condition(std::move(conditionExpression)),
          thenBranch(std::move(thenStatement)), elseBranch(std::move(elseStatement)) {}

    ExpressionPtr condition;
    StatementPtr thenBranch;
    StatementPtr elseBranch;
};

struct WhileStatement final : Statement {
    WhileStatement(ExpressionPtr conditionExpression, StatementPtr loopBody,
                   std::size_t sourceLine)
        : Statement(sourceLine), condition(std::move(conditionExpression)),
          body(std::move(loopBody)) {}

    ExpressionPtr condition;
    StatementPtr body;
};

struct ReturnStatement final : Statement {
    ReturnStatement(ExpressionPtr returnValue, std::size_t sourceLine)
        : Statement(sourceLine), value(std::move(returnValue)) {}

    ExpressionPtr value;
};

using Program = std::vector<StatementPtr>;

}
