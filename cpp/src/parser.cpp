#include "parser.hpp"

#include <utility>

namespace lox {

ParseError::ParseError(std::size_t line, std::size_t column, const std::string& message)
    : std::runtime_error(message), line_(line), column_(column) {}

std::size_t ParseError::line() const noexcept {
    return line_;
}

std::size_t ParseError::column() const noexcept {
    return column_;
}

Parser::Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)) {}

Program Parser::parse() {
    Program program;
    while (!isAtEnd()) {
        program.push_back(statement());
    }
    return program;
}

StatementPtr Parser::statement() {
    if (match({TokenType::Print})) {
        return printStatement();
    }
    return expressionStatement();
}

StatementPtr Parser::printStatement() {
    const std::size_t line = previous().line;
    auto value = expression();
    consume(TokenType::Semicolon, "Expected ';' after value.");
    return std::make_unique<PrintStatement>(std::move(value), line);
}

StatementPtr Parser::expressionStatement() {
    auto value = expression();
    consume(TokenType::Semicolon, "Expected ';' after expression.");
    return std::make_unique<ExpressionStatement>(std::move(value));
}

ExpressionPtr Parser::expression() {
    return equality();
}

ExpressionPtr Parser::equality() {
    auto expression = comparison();
    while (match({TokenType::BangEqual, TokenType::EqualEqual})) {
        Token operatorToken = previous();
        auto right = comparison();
        expression = std::make_unique<BinaryExpression>(
            std::move(expression), std::move(operatorToken), std::move(right));
    }
    return expression;
}

ExpressionPtr Parser::comparison() {
    auto expression = term();
    while (match({TokenType::Greater, TokenType::GreaterEqual, TokenType::Less,
                  TokenType::LessEqual})) {
        Token operatorToken = previous();
        auto right = term();
        expression = std::make_unique<BinaryExpression>(
            std::move(expression), std::move(operatorToken), std::move(right));
    }
    return expression;
}

ExpressionPtr Parser::term() {
    auto expression = factor();
    while (match({TokenType::Minus, TokenType::Plus})) {
        Token operatorToken = previous();
        auto right = factor();
        expression = std::make_unique<BinaryExpression>(
            std::move(expression), std::move(operatorToken), std::move(right));
    }
    return expression;
}

ExpressionPtr Parser::factor() {
    auto expression = unary();
    while (match({TokenType::Slash, TokenType::Star})) {
        Token operatorToken = previous();
        auto right = unary();
        expression = std::make_unique<BinaryExpression>(
            std::move(expression), std::move(operatorToken), std::move(right));
    }
    return expression;
}

ExpressionPtr Parser::unary() {
    if (match({TokenType::Bang, TokenType::Minus, TokenType::Plus})) {
        Token operatorToken = previous();
        auto right = unary();
        return std::make_unique<UnaryExpression>(std::move(operatorToken), std::move(right));
    }
    return primary();
}

ExpressionPtr Parser::primary() {
    if (match({TokenType::False})) {
        return std::make_unique<LiteralExpression>(false, previous().line);
    }
    if (match({TokenType::True})) {
        return std::make_unique<LiteralExpression>(true, previous().line);
    }
    if (match({TokenType::Nil})) {
        return std::make_unique<LiteralExpression>(std::monostate{}, previous().line);
    }
    if (match({TokenType::Number})) {
        return std::make_unique<LiteralExpression>(*previous().number, previous().line);
    }
    if (match({TokenType::LeftParen})) {
        const std::size_t line = previous().line;
        auto grouped = expression();
        consume(TokenType::RightParen, "Expected ')' after expression.");
        return std::make_unique<GroupingExpression>(std::move(grouped), line);
    }

    throw ParseError(peek().line, peek().column, "Expected expression.");
}

bool Parser::match(std::initializer_list<TokenType> types) {
    for (const TokenType type : types) {
        if (check(type)) {
            advance();
            return true;
        }
    }
    return false;
}

bool Parser::check(TokenType type) const {
    if (isAtEnd()) {
        return type == TokenType::EndOfFile;
    }
    return peek().type == type;
}

const Token& Parser::advance() {
    if (!isAtEnd()) {
        ++current_;
    }
    return previous();
}

bool Parser::isAtEnd() const {
    return peek().type == TokenType::EndOfFile;
}

const Token& Parser::peek() const {
    return tokens_[current_];
}

const Token& Parser::previous() const {
    return tokens_[current_ - 1];
}

const Token& Parser::consume(TokenType type, const std::string& message) {
    if (check(type)) {
        return advance();
    }
    throw ParseError(peek().line, peek().column, message);
}

}
