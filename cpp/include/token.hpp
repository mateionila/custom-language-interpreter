#pragma once

#include <cstddef>
#include <optional>
#include <string>

namespace custom_lang {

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
    AndAnd,
    OrOr,
    Identifier,
    Number,
    Else,
    False,
    Fn,
    If,
    Let,
    None,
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
