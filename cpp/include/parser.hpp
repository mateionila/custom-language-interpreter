#pragma once

#include "ast.hpp"
#include "token.hpp"

#include <initializer_list>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace custom_lang {

class ParseError : public std::runtime_error {
public:
    ParseError(std::size_t line, std::size_t column, const std::string& message);

    std::size_t line() const noexcept;
    std::size_t column() const noexcept;

private:
    std::size_t line_;
    std::size_t column_;
};

class Parser {
public:
    explicit Parser(std::vector<Token> tokens);

    Program parse();

private:
    StatementPtr declaration();
    StatementPtr variableDeclaration(bool isMutable);
    StatementPtr functionDeclaration();
    StatementPtr statement();
    StatementPtr ifStatement();
    StatementPtr whileStatement();
    StatementPtr returnStatement();
    StatementPtr blockStatement();
    StatementPtr expressionStatement();
    std::vector<StatementPtr> block();
    ExpressionPtr expression();
    ExpressionPtr assignment();
    ExpressionPtr logicalOr();
    ExpressionPtr logicalAnd();
    ExpressionPtr equality();
    ExpressionPtr comparison();
    ExpressionPtr term();
    ExpressionPtr factor();
    ExpressionPtr unary();
    ExpressionPtr call();
    ExpressionPtr finishCall(ExpressionPtr callee);
    ExpressionPtr primary();
    ExpressionPtr anonymousFunction();
    std::pair<std::vector<Token>, std::vector<StatementPtr>> functionBody();
    bool match(std::initializer_list<TokenType> types);
    bool check(TokenType type) const;
    bool checkNext(TokenType type) const;
    const Token& advance();
    bool isAtEnd() const;
    const Token& peek() const;
    const Token& previous() const;
    const Token& consume(TokenType type, const std::string& message);

    std::vector<Token> tokens_;
    std::size_t current_ = 0;
};

}
