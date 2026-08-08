#pragma once

#include "ast.hpp"
#include "chunk.hpp"

#include <stdexcept>
#include <string>

namespace lox {

class CompileError : public std::runtime_error {
public:
    CompileError(std::size_t line, const std::string& message);

    std::size_t line() const noexcept;

private:
    std::size_t line_;
};

class Compiler {
public:
    Chunk compile(const Program& program);

private:
    void compileStatement(const Statement& statement, bool preserveResult);
    void compileExpression(const Expression& expression);
    void emitConstant(const Value& value, std::size_t line);
    void emitOp(OpCode opCode, std::size_t line);

    Chunk chunk_;
};

}
