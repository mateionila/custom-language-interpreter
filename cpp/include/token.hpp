#pragma once

#include <cstddef>
#include <optional>
#include <string>

namespace lox {

enum class TokenType {
    LeftParen,
    RightParen,
    LeftBrace,
    RightBrace,
    Comma,
    Minus,
    Plus,
    Semicolon,
    Slash,
    Star,
    Bang,
    BangEqual,
    Equal,
    EqualEqual,
    Greater,
    GreaterEqual,
    Less,
    LessEqual,
    Identifier,
    Number,
    And,
    Else,
    False,
    Fun,
    If,
    Nil,
    Or,
    Print,
    Return,
    True,
    Var,
    While,
    EndOfFile,
};

struct Token {
    TokenType type;
    std::string lexeme;
    std::optional<double> number;
    std::size_t line;
    std::size_t column;
};

}
