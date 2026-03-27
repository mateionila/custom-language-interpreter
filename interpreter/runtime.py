from __future__ import annotations

from dataclasses import dataclass, field
from abc import ABC, abstractmethod
from typing import TextIO
import sys

from . import ast_nodes as ast
from .errors import ReturnSignal, RuntimeError
from .tokens import TokenType


@dataclass(slots=True)
class Environment:
    values: dict[str, object] = field(default_factory=dict)
    parent: "Environment | None" = None

    def define(self, name: str, value: object) -> None:
        self.values[name] = value

    def get(self, name: str) -> object:
        if name in self.values:
            return self.values[name]
        if self.parent is not None:
            return self.parent.get(name)
        raise RuntimeError(f"Undefined variable '{name}'.")

    def assign(self, name: str, value: object) -> None:
        if name in self.values:
            self.values[name] = value
            return
        if self.parent is not None:
            self.parent.assign(name, value)
            return
        raise RuntimeError(f"Undefined variable '{name}'.")


class CallableValue(ABC):
    @abstractmethod
    def arity(self) -> int:
        raise NotImplementedError

    @abstractmethod
    def call(self, interpreter: "Interpreter", arguments: list[object]) -> object:
        raise NotImplementedError


@dataclass(slots=True)
class UserFunction(CallableValue):
    declaration: ast.FunctionDeclaration
    closure: Environment

    def arity(self) -> int:
        return len(self.declaration.params)

    def call(self, interpreter: "Interpreter", arguments: list[object]) -> object:
        environment = Environment(parent=self.closure)
        for parameter, argument in zip(self.declaration.params, arguments, strict=True):
            environment.define(str(parameter.value), argument)

        try:
            interpreter.execute_block(self.declaration.body.children, environment)
        except ReturnSignal as signal:
            return signal.value
        return None


class NodeVisitor:
    def visit(self, node: ast.ASTNode) -> object:
        method_name = f"visit_{type(node).__name__}"
        visitor = getattr(self, method_name, self.generic_visit)
        return visitor(node)

    def generic_visit(self, node: ast.ASTNode) -> object:
        raise RuntimeError(f"No visitor implemented for {type(node).__name__}.")


class Interpreter(NodeVisitor):
    def __init__(self, environment: Environment | None = None, output: TextIO | None = None):
        self.environment = environment or Environment()
        self.output = output or sys.stdout

    def execute(self, statements: list[ast.Statement]) -> object:
        result = None
        for statement in statements:
            result = self.visit(statement)
        return result

    def execute_block(self, statements: list[ast.Statement], environment: Environment) -> None:
        previous_environment = self.environment
        try:
            self.environment = environment
            for statement in statements:
                self.visit(statement)
        finally:
            self.environment = previous_environment

    def is_truthy(self, value: object) -> bool:
        if value is None:
            return False
        if isinstance(value, bool):
            return value
        return True

    def visit_FunctionDeclaration(self, node: ast.FunctionDeclaration) -> object:
        function = UserFunction(declaration=node, closure=self.environment)
        self.environment.define(str(node.name.value), function)
        return function

    def visit_CallExpression(self, node: ast.CallExpression) -> object:
        callee = self.visit(node.callee)
        if not isinstance(callee, CallableValue):
            raise RuntimeError("Only functions can be called.")

        arguments = [self.visit(argument) for argument in node.arguments]
        expected_arity = callee.arity()
        if len(arguments) != expected_arity:
            raise RuntimeError(f"Expected {expected_arity} arguments but got {len(arguments)}.")
        return callee.call(self, arguments)

    def visit_ReturnStatement(self, node: ast.ReturnStatement) -> object:
        value = self.visit(node.value) if node.value is not None else None
        raise ReturnSignal(value)

    def visit_WhileStatement(self, node: ast.WhileStatement) -> None:
        while self.is_truthy(self.visit(node.condition)):
            self.visit(node.body)
        return None

    def visit_IfStatement(self, node: ast.IfStatement) -> None:
        if self.is_truthy(self.visit(node.condition)):
            self.visit(node.then_branch)
        elif node.else_branch is not None:
            self.visit(node.else_branch)
        return None

    def visit_LogicalExpression(self, node: ast.LogicalExpression) -> object:
        left = self.visit(node.left)
        if node.operator.type == TokenType.OR:
            if self.is_truthy(left):
                return left
        elif not self.is_truthy(left):
            return left
        return self.visit(node.right)

    def visit_Block(self, node: ast.Block) -> None:
        self.execute_block(node.children, Environment(parent=self.environment))
        return None

    def visit_Variable(self, node: ast.Variable) -> object:
        return self.environment.get(str(node.name.value))

    def visit_Assign(self, node: ast.Assign) -> object:
        value = self.visit(node.value)
        self.environment.assign(str(node.name.value), value)
        return value

    def visit_VarDeclaration(self, node: ast.VarDeclaration) -> None:
        value = self.visit(node.initializer) if node.initializer is not None else None
        self.environment.define(str(node.name.value), value)
        return None

    def visit_NumberLiteral(self, node: ast.NumberLiteral) -> int:
        return node.value

    def visit_PrintStatement(self, node: ast.PrintStatement) -> None:
        print(self.visit(node.expression), file=self.output)
        return None

    def visit_NilLiteral(self, node: ast.NilLiteral) -> None:
        return node.value

    def visit_BoolLiteral(self, node: ast.BoolLiteral) -> bool:
        return node.value

    def visit_UnaryExpression(self, node: ast.UnaryExpression) -> object:
        operator = node.operator.type
        right = self.visit(node.right)

        if operator == TokenType.PLUS:
            return +right
        if operator == TokenType.MINUS:
            return -right
        if operator == TokenType.BANG:
            return not self.is_truthy(right)
        raise RuntimeError(f"Invalid unary operator: {operator}.")

    def visit_ExpressionStatement(self, node: ast.ExpressionStatement) -> object:
        return self.visit(node.expression)

    def visit_BinaryExpression(self, node: ast.BinaryExpression) -> object:
        left = self.visit(node.left)
        right = self.visit(node.right)
        operator = node.operator.type

        if operator == TokenType.PLUS:
            return left + right
        if operator == TokenType.MINUS:
            return left - right
        if operator == TokenType.MUL:
            return left * right
        if operator == TokenType.DIV:
            return left // right
        if operator == TokenType.EQUAL_EQUAL:
            return left == right
        if operator == TokenType.BANG_EQUAL:
            return left != right
        if operator == TokenType.GREATER:
            return left > right
        if operator == TokenType.GREATER_EQUAL:
            return left >= right
        if operator == TokenType.LESS:
            return left < right
        if operator == TokenType.LESS_EQUAL:
            return left <= right
        raise RuntimeError(f"Invalid operator: {operator}.")
