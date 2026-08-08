#include "compiler.hpp"

#include "token.hpp"

#include <limits>
#include <utility>

namespace lox {

CompileError::CompileError(std::size_t line, const std::string& message)
    : std::runtime_error(message), line_(line) {}

std::size_t CompileError::line() const noexcept {
    return line_;
}

Chunk Compiler::compile(const Program& program) {
    chunk_ = Chunk{};
    for (std::size_t index = 0; index < program.size(); ++index) {
        const bool preserveResult = index + 1 == program.size() &&
                                    dynamic_cast<ExpressionStatement*>(program[index].get()) != nullptr;
        compileStatement(*program[index], preserveResult);
    }
    const std::size_t finalLine = program.empty() ? 1 : program.back()->line;
    emitOp(OpCode::Return, finalLine);
    return std::move(chunk_);
}

void Compiler::compileStatement(const Statement& statement, bool preserveResult) {
    if (const auto* printStatement = dynamic_cast<const PrintStatement*>(&statement)) {
        compileExpression(*printStatement->expression);
        emitOp(OpCode::Print, printStatement->line);
        return;
    }
    if (const auto* expressionStatement =
            dynamic_cast<const ExpressionStatement*>(&statement)) {
        compileExpression(*expressionStatement->expression);
        if (!preserveResult) {
            emitOp(OpCode::Pop, expressionStatement->line);
        }
        return;
    }
    throw CompileError(statement.line, "Unsupported statement.");
}

void Compiler::compileExpression(const Expression& expression) {
    if (const auto* literal = dynamic_cast<const LiteralExpression*>(&expression)) {
        if (isNil(literal->value)) {
            emitOp(OpCode::Nil, literal->line);
        } else if (const auto boolean = std::get_if<bool>(&literal->value)) {
            emitOp(*boolean ? OpCode::True : OpCode::False, literal->line);
        } else {
            emitConstant(literal->value, literal->line);
        }
        return;
    }
    if (const auto* grouping = dynamic_cast<const GroupingExpression*>(&expression)) {
        compileExpression(*grouping->expression);
        return;
    }
    if (const auto* unary = dynamic_cast<const UnaryExpression*>(&expression)) {
        compileExpression(*unary->right);
        switch (unary->operatorToken.type) {
            case TokenType::Bang:
                emitOp(OpCode::Not, unary->line);
                return;
            case TokenType::Minus:
                emitOp(OpCode::Negate, unary->line);
                return;
            case TokenType::Plus:
                emitOp(OpCode::Positive, unary->line);
                return;
            default:
                throw CompileError(unary->line, "Unsupported unary operator.");
        }
    }
    if (const auto* binary = dynamic_cast<const BinaryExpression*>(&expression)) {
        compileExpression(*binary->left);
        compileExpression(*binary->right);
        switch (binary->operatorToken.type) {
            case TokenType::EqualEqual:
                emitOp(OpCode::Equal, binary->line);
                return;
            case TokenType::BangEqual:
                emitOp(OpCode::Equal, binary->line);
                emitOp(OpCode::Not, binary->line);
                return;
            case TokenType::Greater:
                emitOp(OpCode::Greater, binary->line);
                return;
            case TokenType::GreaterEqual:
                emitOp(OpCode::Less, binary->line);
                emitOp(OpCode::Not, binary->line);
                return;
            case TokenType::Less:
                emitOp(OpCode::Less, binary->line);
                return;
            case TokenType::LessEqual:
                emitOp(OpCode::Greater, binary->line);
                emitOp(OpCode::Not, binary->line);
                return;
            case TokenType::Plus:
                emitOp(OpCode::Add, binary->line);
                return;
            case TokenType::Minus:
                emitOp(OpCode::Subtract, binary->line);
                return;
            case TokenType::Star:
                emitOp(OpCode::Multiply, binary->line);
                return;
            case TokenType::Slash:
                emitOp(OpCode::Divide, binary->line);
                return;
            default:
                throw CompileError(binary->line, "Unsupported binary operator.");
        }
    }
    throw CompileError(expression.line, "Unsupported expression.");
}

void Compiler::emitConstant(const Value& value, std::size_t line) {
    std::uint16_t index;
    try {
        index = chunk_.addConstant(value);
    } catch (const std::length_error& error) {
        throw CompileError(line, error.what());
    }
    emitOp(OpCode::Constant, line);
    chunk_.writeByte(static_cast<std::uint8_t>(index >> 8U), line);
    chunk_.writeByte(static_cast<std::uint8_t>(index & 0xffU), line);
}

void Compiler::emitOp(OpCode opCode, std::size_t line) {
    chunk_.writeOp(opCode, line);
}

}
