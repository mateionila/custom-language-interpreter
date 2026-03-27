from __future__ import annotations

from dataclasses import dataclass
from enum import Enum


class TokenType(str, Enum):
    INTEGER = "INTEGER"
    PLUS = "PLUS"
    MINUS = "MINUS"
    MUL = "MUL"
    DIV = "DIV"
    LPAREN = "LPAREN"
    RPAREN = "RPAREN"
    EOF = "EOF"
    EQUAL_EQUAL = "EQUAL_EQUAL"
    BANG_EQUAL = "BANG_EQUAL"
    GREATER = "GREATER"
    GREATER_EQUAL = "GREATER_EQUAL"
    LESS = "LESS"
    LESS_EQUAL = "LESS_EQUAL"
    PRINT = "PRINT"
    SEMICOLON = "SEMICOLON"
    TRUE = "TRUE"
    FALSE = "FALSE"
    NIL = "NIL"
    VAR = "VAR"
    EQUAL = "EQUAL"
    IDENTIFIER = "IDENTIFIER"
    LBRACE = "LBRACE"
    RBRACE = "RBRACE"
    IF = "IF"
    ELSE = "ELSE"
    WHILE = "WHILE"
    AND = "AND"
    OR = "OR"
    BANG = "BANG"
    FUN = "FUN"
    RETURN = "RETURN"
    COMMA = "COMMA"


KEYWORDS = {
    "print": TokenType.PRINT,
    "nil": TokenType.NIL,
    "true": TokenType.TRUE,
    "false": TokenType.FALSE,
    "var": TokenType.VAR,
    "if": TokenType.IF,
    "else": TokenType.ELSE,
    "while": TokenType.WHILE,
    "and": TokenType.AND,
    "or": TokenType.OR,
    "fun": TokenType.FUN,
    "return": TokenType.RETURN,
}


SINGLE_CHAR_TOKENS = {
    "+": TokenType.PLUS,
    "-": TokenType.MINUS,
    "*": TokenType.MUL,
    "/": TokenType.DIV,
    ";": TokenType.SEMICOLON,
    "(": TokenType.LPAREN,
    ")": TokenType.RPAREN,
    "{": TokenType.LBRACE,
    "}": TokenType.RBRACE,
    ",": TokenType.COMMA,
}


@dataclass(frozen=True, slots=True)
class Token:
    type: TokenType
    value: object
