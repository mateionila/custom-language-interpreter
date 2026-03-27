from __future__ import annotations

from .ast_nodes import (
    Assign,
    BinaryExpression,
    Block,
    BoolLiteral,
    CallExpression,
    Expression,
    ExpressionStatement,
    FunctionDeclaration,
    IfStatement,
    LogicalExpression,
    NilLiteral,
    NumberLiteral,
    PrintStatement,
    ReturnStatement,
    Statement,
    UnaryExpression,
    VarDeclaration,
    Variable,
    WhileStatement,
)
from .errors import ParserError
from .tokens import Token, TokenType


class Parser:
    def __init__(self, tokens: list[Token]):
        self.tokens = tokens
        self.current = 0

    def parse(self) -> list[Statement]:
        statements: list[Statement] = []
        while not self.is_at_end():
            statements.append(self.statement())
        return statements

    def statement(self) -> Statement:
        if self.match(TokenType.PRINT):
            return self.print_statement()
        if self.match(TokenType.VAR):
            return self.var_declaration()
        if self.match(TokenType.LBRACE):
            return self.block()
        if self.match(TokenType.IF):
            return self.if_statement()
        if self.match(TokenType.WHILE):
            return self.while_statement()
        if self.match(TokenType.FUN):
            return self.function_declaration()
        if self.match(TokenType.RETURN):
            return self.return_statement()
        return self.expression_statement()

    def block(self) -> Block:
        statements: list[Statement] = []
        while not self.check(TokenType.RBRACE) and not self.is_at_end():
            statements.append(self.statement())
        self.consume(TokenType.RBRACE, "Expected '}' after block.")
        return Block(children=statements)

    def function_declaration(self) -> FunctionDeclaration:
        name = self.consume(TokenType.IDENTIFIER, "Expected function name.")
        self.consume(TokenType.LPAREN, "Expected '(' after function name.")

        params: list[Token] = []
        if not self.check(TokenType.RPAREN):
            params.append(self.consume(TokenType.IDENTIFIER, "Expected parameter name."))
            while self.match(TokenType.COMMA):
                params.append(self.consume(TokenType.IDENTIFIER, "Expected parameter name."))

        self.consume(TokenType.RPAREN, "Expected ')' after parameters.")
        self.consume(TokenType.LBRACE, "Expected '{' before function body.")
        body = self.block()
        return FunctionDeclaration(name=name, params=params, body=body)

    def return_statement(self) -> ReturnStatement:
        value = None
        if not self.check(TokenType.SEMICOLON):
            value = self.expression()
        self.consume(TokenType.SEMICOLON, "Expected ';' after return value.")
        return ReturnStatement(value=value)

    def while_statement(self) -> WhileStatement:
        self.consume(TokenType.LPAREN, "Expected '(' after 'while'.")
        condition = self.expression()
        self.consume(TokenType.RPAREN, "Expected ')' after while condition.")
        body = self.statement()
        return WhileStatement(condition=condition, body=body)

    def if_statement(self) -> IfStatement:
        self.consume(TokenType.LPAREN, "Expected '(' after 'if'.")
        condition = self.expression()
        self.consume(TokenType.RPAREN, "Expected ')' after if condition.")

        then_branch = self.statement()
        else_branch = self.statement() if self.match(TokenType.ELSE) else None
        return IfStatement(condition=condition, then_branch=then_branch, else_branch=else_branch)

    def print_statement(self) -> PrintStatement:
        expression = self.expression()
        self.consume(TokenType.SEMICOLON, "Expected ';' after print statement.")
        return PrintStatement(expression=expression)

    def var_declaration(self) -> VarDeclaration:
        name = self.consume(TokenType.IDENTIFIER, "Expected variable name.")
        initializer = self.expression() if self.match(TokenType.EQUAL) else None
        self.consume(TokenType.SEMICOLON, "Expected ';' after variable declaration.")
        return VarDeclaration(name=name, initializer=initializer)

    def expression_statement(self) -> ExpressionStatement:
        expression = self.expression()
        self.consume(TokenType.SEMICOLON, "Expected ';' after expression.")
        return ExpressionStatement(expression=expression)

    def expression(self) -> Expression:
        return self.assignment()

    def assignment(self) -> Expression:
        target = self.or_expression()

        if self.match(TokenType.EQUAL):
            value = self.assignment()
            if isinstance(target, Variable):
                return Assign(name=target.name, value=value)
            raise ParserError("Invalid assignment target.")

        return target

    def or_expression(self) -> Expression:
        node = self.and_expression()
        while self.match(TokenType.OR):
            operator = self.previous()
            node = LogicalExpression(left=node, operator=operator, right=self.and_expression())
        return node

    def and_expression(self) -> Expression:
        node = self.equality()
        while self.match(TokenType.AND):
            operator = self.previous()
            node = LogicalExpression(left=node, operator=operator, right=self.equality())
        return node

    def equality(self) -> Expression:
        node = self.comparison()
        while self.match(TokenType.EQUAL_EQUAL, TokenType.BANG_EQUAL):
            operator = self.previous()
            node = BinaryExpression(left=node, operator=operator, right=self.comparison())
        return node

    def comparison(self) -> Expression:
        node = self.term()
        while self.match(
            TokenType.GREATER,
            TokenType.GREATER_EQUAL,
            TokenType.LESS,
            TokenType.LESS_EQUAL,
        ):
            operator = self.previous()
            node = BinaryExpression(left=node, operator=operator, right=self.term())
        return node

    def term(self) -> Expression:
        node = self.factor()
        while self.match(TokenType.PLUS, TokenType.MINUS):
            operator = self.previous()
            node = BinaryExpression(left=node, operator=operator, right=self.factor())
        return node

    def factor(self) -> Expression:
        node = self.unary()
        while self.match(TokenType.MUL, TokenType.DIV):
            operator = self.previous()
            node = BinaryExpression(left=node, operator=operator, right=self.unary())
        return node

    def unary(self) -> Expression:
        if self.match(TokenType.PLUS, TokenType.MINUS, TokenType.BANG):
            operator = self.previous()
            return UnaryExpression(operator=operator, right=self.unary())
        return self.call()

    def call(self) -> Expression:
        expression = self.primary()
        while self.match(TokenType.LPAREN):
            expression = self.finish_call(expression)
        return expression

    def finish_call(self, callee: Expression) -> CallExpression:
        arguments: list[Expression] = []
        if not self.check(TokenType.RPAREN):
            arguments.append(self.expression())
            while self.match(TokenType.COMMA):
                arguments.append(self.expression())

        self.consume(TokenType.RPAREN, "Expected ')' after arguments.")
        return CallExpression(callee=callee, arguments=arguments)

    def primary(self) -> Expression:
        if self.match(TokenType.INTEGER):
            return NumberLiteral(self.previous())
        if self.match(TokenType.IDENTIFIER):
            return Variable(self.previous())
        if self.match(TokenType.NIL):
            return NilLiteral()
        if self.match(TokenType.TRUE):
            return BoolLiteral(True)
        if self.match(TokenType.FALSE):
            return BoolLiteral(False)
        if self.match(TokenType.LPAREN):
            expression = self.expression()
            self.consume(TokenType.RPAREN, "Expected ')' after expression.")
            return expression

        raise ParserError(f"Unexpected token: {self.peek()}")

    def match(self, *types: TokenType) -> bool:
        for token_type in types:
            if self.check(token_type):
                self.advance()
                return True
        return False

    def consume(self, token_type: TokenType, message: str) -> Token:
        if self.check(token_type):
            return self.advance()
        raise ParserError(message)

    def check(self, token_type: TokenType) -> bool:
        if self.is_at_end():
            return token_type == TokenType.EOF
        return self.peek().type == token_type

    def advance(self) -> Token:
        if not self.is_at_end():
            self.current += 1
        return self.previous()

    def is_at_end(self) -> bool:
        return self.peek().type == TokenType.EOF

    def peek(self) -> Token:
        return self.tokens[self.current]

    def previous(self) -> Token:
        return self.tokens[self.current - 1]
