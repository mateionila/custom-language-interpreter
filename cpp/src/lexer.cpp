#include "lexer.hpp"

#include <cctype>
#include <unordered_map>

namespace custom_lang {

LexerError::LexerError(std::size_t line, std::size_t column, const std::string& message)
    : std::runtime_error(message), line_(line), column_(column) {}

std::size_t LexerError::line() const noexcept {
    return line_;
}

std::size_t LexerError::column() const noexcept {
    return column_;
}

Lexer::Lexer(std::string_view source) : source_(source) {}

std::vector<Token> Lexer::tokenize() {
    while (!isAtEnd()) {
        start_ = current_;
        tokenLine_ = line_;
        tokenColumn_ = column_;
        scanToken();
    }

    tokens_.push_back(Token{TokenType::EndOfFile, "", std::nullopt, line_, column_});
    return tokens_;
}

bool Lexer::isAtEnd() const {
    return current_ >= source_.size();
}

char Lexer::advance() {
    const char character = source_[current_++];
    if (character == '\n') {
        ++line_;
        column_ = 1;
    } else {
        ++column_;
    }
    return character;
}

bool Lexer::match(char expected) {
    if (isAtEnd() || source_[current_] != expected) {
        return false;
    }
    advance();
    return true;
}

char Lexer::peek() const {
    return isAtEnd() ? '\0' : source_[current_];
}

char Lexer::peekNext() const {
    return current_ + 1 >= source_.size() ? '\0' : source_[current_ + 1];
}

void Lexer::scanToken() {
    const char character = advance();
    switch (character) {
        case '(':
            addToken(TokenType::LeftParen);
            break;
        case ')':
            addToken(TokenType::RightParen);
            break;
        case '{':
            addToken(TokenType::LeftBrace);
            break;
        case '}':
            addToken(TokenType::RightBrace);
            break;
        case ',':
            addToken(TokenType::Comma);
            break;
        case '-':
            addToken(TokenType::Minus);
            break;
        case '+':
            addToken(TokenType::Plus);
            break;
        case ';':
            addToken(TokenType::Semicolon);
            break;
        case '*':
            addToken(TokenType::Star);
            break;
        case '!':
            addToken(match('=') ? TokenType::BangEqual : TokenType::Bang);
            break;
        case '=':
            addToken(match('=') ? TokenType::EqualEqual : TokenType::Equal);
            break;
        case '<':
            addToken(match('=') ? TokenType::LessEqual : TokenType::Less);
            break;
        case '>':
            addToken(match('=') ? TokenType::GreaterEqual : TokenType::Greater);
            break;
        case '&':
            if (!match('&')) {
                throw LexerError(tokenLine_, tokenColumn_, "Expected '&' after '&'.");
            }
            addToken(TokenType::AndAnd);
            break;
        case '|':
            if (!match('|')) {
                throw LexerError(tokenLine_, tokenColumn_, "Expected '|' after '|'.");
            }
            addToken(TokenType::OrOr);
            break;
        case '/':
            if (match('/')) {
                while (peek() != '\n' && !isAtEnd()) {
                    advance();
                }
            } else {
                addToken(TokenType::Slash);
            }
            break;
        case ' ':
        case '\r':
        case '\t':
        case '\n':
            break;
        default:
            if (std::isdigit(static_cast<unsigned char>(character))) {
                number();
            } else if (std::isalpha(static_cast<unsigned char>(character)) || character == '_') {
                identifier();
            } else {
                throw LexerError(tokenLine_, tokenColumn_,
                                 std::string("Unexpected character '") + character + "'.");
            }
            break;
    }
}

void Lexer::number() {
    while (std::isdigit(static_cast<unsigned char>(peek()))) {
        advance();
    }

    if (peek() == '.' && std::isdigit(static_cast<unsigned char>(peekNext()))) {
        advance();
        while (std::isdigit(static_cast<unsigned char>(peek()))) {
            advance();
        }
    }

    const std::string lexeme = source_.substr(start_, current_ - start_);
    try {
        addToken(TokenType::Number, std::stod(lexeme));
    } catch (const std::exception&) {
        throw LexerError(tokenLine_, tokenColumn_, "Invalid number literal.");
    }
}

void Lexer::identifier() {
    while (std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_') {
        advance();
    }

    static const std::unordered_map<std::string, TokenType> keywords{
        {"else", TokenType::Else},   {"false", TokenType::False},
        {"fn", TokenType::Fn},       {"if", TokenType::If},
        {"let", TokenType::Let},     {"none", TokenType::None},
        {"return", TokenType::Return}, {"true", TokenType::True},
        {"var", TokenType::Var},     {"while", TokenType::While},
    };

    const std::string lexeme = source_.substr(start_, current_ - start_);
    const auto keyword = keywords.find(lexeme);
    addToken(keyword == keywords.end() ? TokenType::Identifier : keyword->second);
}

void Lexer::addToken(TokenType type) {
    tokens_.push_back(Token{type, source_.substr(start_, current_ - start_), std::nullopt,
                            tokenLine_, tokenColumn_});
}

void Lexer::addToken(TokenType type, double numberValue) {
    tokens_.push_back(Token{type, source_.substr(start_, current_ - start_), numberValue,
                            tokenLine_, tokenColumn_});
}

}
