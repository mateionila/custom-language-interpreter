from __future__ import annotations

from .errors import LexerError
from .tokens import KEYWORDS, SINGLE_CHAR_TOKENS, Token, TokenType


class Lexer:
    def __init__(self, text: str):
        self.text = text
        self.position = 0
        self.current_char = text[0] if text else None

    def advance(self) -> None:
        self.position += 1
        self.current_char = self.text[self.position] if self.position < len(self.text) else None

    def peek(self) -> str | None:
        next_position = self.position + 1
        if next_position >= len(self.text):
            return None
        return self.text[next_position]

    def tokenize(self) -> list[Token]:
        tokens: list[Token] = []

        while self.current_char is not None:
            if self.current_char.isspace():
                self.skip_whitespace()
                continue

            if self.current_char.isdigit():
                tokens.append(self.read_number())
                continue

            if self.current_char.isalpha() or self.current_char == "_":
                tokens.append(self.read_identifier())
                continue

            token = self.read_operator_or_punctuation()
            if token is not None:
                tokens.append(token)
                continue

            raise LexerError(f"Invalid character: {self.current_char!r}")

        tokens.append(Token(TokenType.EOF, None))
        return tokens

    def skip_whitespace(self) -> None:
        while self.current_char is not None and self.current_char.isspace():
            self.advance()

    def read_number(self) -> Token:
        digits: list[str] = []
        while self.current_char is not None and self.current_char.isdigit():
            digits.append(self.current_char)
            self.advance()
        return Token(TokenType.INTEGER, int("".join(digits)))

    def read_identifier(self) -> Token:
        chars: list[str] = []
        while self.current_char is not None and (
            self.current_char.isalnum() or self.current_char == "_"
        ):
            chars.append(self.current_char)
            self.advance()

        identifier = "".join(chars)
        token_type = KEYWORDS.get(identifier, TokenType.IDENTIFIER)
        return Token(token_type, identifier)

    def read_operator_or_punctuation(self) -> Token | None:
        two_char_tokens = {
            "==": TokenType.EQUAL_EQUAL,
            "!=": TokenType.BANG_EQUAL,
            ">=": TokenType.GREATER_EQUAL,
            "<=": TokenType.LESS_EQUAL,
        }

        current = self.current_char
        next_char = self.peek()
        pair = f"{current}{next_char}" if next_char is not None else None

        if pair in two_char_tokens:
            self.advance()
            self.advance()
            return Token(two_char_tokens[pair], pair)

        single_char_tokens = {
            "=": TokenType.EQUAL,
            ">": TokenType.GREATER,
            "<": TokenType.LESS,
            "!": TokenType.BANG,
            **SINGLE_CHAR_TOKENS,
        }

        token_type = single_char_tokens.get(current)
        if token_type is None:
            return None

        self.advance()
        return Token(token_type, current)
