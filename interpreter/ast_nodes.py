from __future__ import annotations

from dataclasses import dataclass

from .tokens import Token


class ASTNode:
    pass


class Statement(ASTNode):
    pass


class Expression(ASTNode):
    pass


@dataclass(slots=True)
class FunctionDeclaration(Statement):
    name: Token
    params: list[Token]
    body: "Block"


@dataclass(slots=True)
class CallExpression(Expression):
    callee: Expression
    arguments: list[Expression]


@dataclass(slots=True)
class ReturnStatement(Statement):
    value: Expression | None


@dataclass(slots=True)
class LogicalExpression(Expression):
    left: Expression
    operator: Token
    right: Expression


@dataclass(slots=True)
class WhileStatement(Statement):
    condition: Expression
    body: Statement


@dataclass(slots=True)
class IfStatement(Statement):
    condition: Expression
    then_branch: Statement
    else_branch: Statement | None


@dataclass(slots=True)
class PrintStatement(Statement):
    expression: Expression


@dataclass(slots=True)
class BoolLiteral(Expression):
    value: bool


@dataclass(slots=True)
class NilLiteral(Expression):
    value: None = None


@dataclass(slots=True)
class ExpressionStatement(Statement):
    expression: Expression


@dataclass(slots=True)
class BinaryExpression(Expression):
    left: Expression
    operator: Token
    right: Expression


@dataclass(slots=True)
class Block(Statement):
    children: list[Statement]


@dataclass(slots=True)
class VarDeclaration(Statement):
    name: Token
    initializer: Expression | None


@dataclass(slots=True)
class Variable(Expression):
    name: Token


@dataclass(slots=True)
class Assign(Expression):
    name: Token
    value: Expression


@dataclass(slots=True)
class UnaryExpression(Expression):
    operator: Token
    right: Expression


@dataclass(slots=True)
class NumberLiteral(Expression):
    token: Token

    @property
    def value(self) -> int:
        return int(self.token.value)
