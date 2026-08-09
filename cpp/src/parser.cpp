#include "parser.hpp"

#include <utility>

namespace custom_lang {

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
        program.push_back(declaration());
    }
    return program;
}

StatementPtr Parser::declaration() {
    if (match({TokenType::Let})) {
        return variableDeclaration(false);
    }
    if (match({TokenType::Var})) {
        return variableDeclaration(true);
    }
    if (check(TokenType::Fn) && checkNext(TokenType::Identifier)) {
        advance();
        return functionDeclaration();
    }
    return statement();
}

StatementPtr Parser::variableDeclaration(bool isMutable) {
    Token name = consume(TokenType::Identifier, "Expected binding name.");
    consume(TokenType::Equal, "Expected '=' after binding name.");
    auto initializer = expression();
    consume(TokenType::Semicolon, "Expected ';' after declaration.");
    return std::make_unique<VariableDeclaration>(
        std::move(name), std::move(initializer), isMutable);
}

StatementPtr Parser::functionDeclaration() {
    Token name = consume(TokenType::Identifier, "Expected function name.");
    auto [parameters, body] = functionBody();
    return std::make_unique<FunctionDeclaration>(
        std::move(name), std::move(parameters), std::move(body));
}

StatementPtr Parser::statement() {
    if (match({TokenType::If})) {
        return ifStatement();
    }
    if (match({TokenType::While})) {
        return whileStatement();
    }
    if (match({TokenType::Return})) {
        return returnStatement();
    }
    if (match({TokenType::LeftBrace})) {
        return blockStatement();
    }
    return expressionStatement();
}

StatementPtr Parser::ifStatement() {
    const std::size_t line = previous().line;
    consume(TokenType::LeftParen, "Expected '(' after 'if'.");
    auto condition = expression();
    consume(TokenType::RightParen, "Expected ')' after condition.");
    auto thenBranch = statement();
    StatementPtr elseBranch;
    if (match({TokenType::Else})) {
        elseBranch = statement();
    }
    return std::make_unique<IfStatement>(
        std::move(condition), std::move(thenBranch), std::move(elseBranch), line);
}

StatementPtr Parser::whileStatement() {
    const std::size_t line = previous().line;
    consume(TokenType::LeftParen, "Expected '(' after 'while'.");
    auto condition = expression();
    consume(TokenType::RightParen, "Expected ')' after condition.");
    auto body = statement();
    return std::make_unique<WhileStatement>(std::move(condition), std::move(body), line);
}

StatementPtr Parser::returnStatement() {
    const std::size_t line = previous().line;
    ExpressionPtr value;
    if (!check(TokenType::Semicolon)) {
        value = expression();
    }
    consume(TokenType::Semicolon, "Expected ';' after return value.");
    return std::make_unique<ReturnStatement>(std::move(value), line);
}

StatementPtr Parser::blockStatement() {
    const std::size_t line = previous().line;
    return std::make_unique<BlockStatement>(block(), line);
}

StatementPtr Parser::expressionStatement() {
    auto value = expression();
    consume(TokenType::Semicolon, "Expected ';' after expression.");
    return std::make_unique<ExpressionStatement>(std::move(value));
}

std::vector<StatementPtr> Parser::block() {
    std::vector<StatementPtr> statements;
    while (!check(TokenType::RightBrace) && !isAtEnd()) {
        statements.push_back(declaration());
    }
    consume(TokenType::RightBrace, "Expected '}' after block.");
    return statements;
}

ExpressionPtr Parser::expression() {
    return assignment();
}

ExpressionPtr Parser::assignment() {
    auto target = logicalOr();
    if (match({TokenType::Equal})) {
        const Token equals = previous();
        auto value = assignment();
        if (const auto* variable = dynamic_cast<const VariableExpression*>(target.get())) {
            return std::make_unique<AssignExpression>(variable->name, std::move(value));
        }
        throw ParseError(equals.line, equals.column, "Invalid assignment target.");
    }
    return target;
}

ExpressionPtr Parser::logicalOr() {
    auto expression = logicalAnd();
    while (match({TokenType::OrOr})) {
        Token operatorToken = previous();
        auto right = logicalAnd();
        expression = std::make_unique<LogicalExpression>(
            std::move(expression), std::move(operatorToken), std::move(right));
    }
    return expression;
}

ExpressionPtr Parser::logicalAnd() {
    auto expression = equality();
    while (match({TokenType::AndAnd})) {
        Token operatorToken = previous();
        auto right = equality();
        expression = std::make_unique<LogicalExpression>(
            std::move(expression), std::move(operatorToken), std::move(right));
    }
    return expression;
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
    if (match({TokenType::Bang, TokenType::Minus})) {
        Token operatorToken = previous();
        auto right = unary();
        return std::make_unique<UnaryExpression>(std::move(operatorToken), std::move(right));
    }
    return call();
}

ExpressionPtr Parser::call() {
    auto expression = primary();
    while (match({TokenType::LeftParen})) {
        expression = finishCall(std::move(expression));
    }
    return expression;
}

ExpressionPtr Parser::finishCall(ExpressionPtr callee) {
    std::vector<ExpressionPtr> arguments;
    if (!check(TokenType::RightParen)) {
        do {
            arguments.push_back(expression());
        } while (match({TokenType::Comma}));
    }
    Token closingParenthesis = consume(TokenType::RightParen, "Expected ')' after arguments.");
    return std::make_unique<CallExpression>(
        std::move(callee), std::move(closingParenthesis), std::move(arguments));
}

ExpressionPtr Parser::primary() {
    if (match({TokenType::False})) {
        return std::make_unique<LiteralExpression>(false, previous().line);
    }
    if (match({TokenType::True})) {
        return std::make_unique<LiteralExpression>(true, previous().line);
    }
    if (match({TokenType::None})) {
        return std::make_unique<LiteralExpression>(std::monostate{}, previous().line);
    }
    if (match({TokenType::Number})) {
        return std::make_unique<LiteralExpression>(*previous().number, previous().line);
    }
    if (match({TokenType::Identifier})) {
        return std::make_unique<VariableExpression>(previous());
    }
    if (match({TokenType::Fn})) {
        return anonymousFunction();
    }
    if (match({TokenType::LeftParen})) {
        const std::size_t line = previous().line;
        auto grouped = expression();
        consume(TokenType::RightParen, "Expected ')' after expression.");
        return std::make_unique<GroupingExpression>(std::move(grouped), line);
    }
    throw ParseError(peek().line, peek().column, "Expected expression.");
}

ExpressionPtr Parser::anonymousFunction() {
    const std::size_t line = previous().line;
    auto [parameters, body] = functionBody();
    return std::make_unique<FunctionExpression>(
        std::move(parameters), std::move(body), line);
}

std::pair<std::vector<Token>, std::vector<StatementPtr>> Parser::functionBody() {
    consume(TokenType::LeftParen, "Expected '(' before parameters.");
    std::vector<Token> parameters;
    if (!check(TokenType::RightParen)) {
        do {
            parameters.push_back(
                consume(TokenType::Identifier, "Expected parameter name."));
        } while (match({TokenType::Comma}));
    }
    consume(TokenType::RightParen, "Expected ')' after parameters.");
    consume(TokenType::LeftBrace, "Expected '{' before function body.");
    return {std::move(parameters), block()};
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

bool Parser::checkNext(TokenType type) const {
    if (current_ + 1 >= tokens_.size()) {
        return false;
    }
    return tokens_[current_ + 1].type == type;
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
