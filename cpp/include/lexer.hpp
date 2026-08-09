#pragma once

#include "token.hpp"

#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace custom_lang {

class LexerError : public std::runtime_error {
public:
    LexerError(std::size_t line, std::size_t column, const std::string& message);

    std::size_t line() const noexcept;
    std::size_t column() const noexcept;

private:
    std::size_t line_;
    std::size_t column_;
};

class Lexer {
public:
    explicit Lexer(std::string_view source);

    std::vector<Token> tokenize();

private:
    bool isAtEnd() const;
    char advance();
    bool match(char expected);
    char peek() const;
    char peekNext() const;
    void scanToken();
    void number();
    void identifier();
    void addToken(TokenType type);
    void addToken(TokenType type, double numberValue);

    std::string source_;
    std::vector<Token> tokens_;
    std::size_t start_ = 0;
    std::size_t current_ = 0;
    std::size_t line_ = 1;
    std::size_t column_ = 1;
    std::size_t tokenLine_ = 1;
    std::size_t tokenColumn_ = 1;
};

}
