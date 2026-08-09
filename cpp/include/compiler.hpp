#pragma once

#include "ast.hpp"
#include "chunk.hpp"

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace custom_lang {

class CompileError : public std::runtime_error {
public:
    CompileError(std::size_t line, const std::string& message);

    std::size_t line() const noexcept;

private:
    std::size_t line_;
};

class Compiler {
public:
    Compiler() = default;
    Chunk compile(const Program& program);

private:
    struct Local {
        std::string name;
        int depth;
        bool isMutable;
        bool initialized;
        bool isCaptured;
    };

    struct Global {
        std::uint16_t slot;
        bool isMutable;
        bool initialized;
    };

    struct UpvalueDescriptor {
        std::uint16_t index;
        bool isLocal;
        bool isMutable;
    };

    Compiler(Compiler* enclosing, std::string functionName);

    void compileStatement(const Statement& statement, bool preserveResult);
    void compileExpression(const Expression& expression);
    void compileVariableDeclaration(const VariableDeclaration& declaration);
    void compileFunctionDeclaration(const FunctionDeclaration& declaration);
    void compileBlock(const BlockStatement& block);
    void compileIf(const IfStatement& statement);
    void compileWhile(const WhileStatement& statement);
    void compileReturn(const ReturnStatement& statement);
    void compileLogical(const LogicalExpression& expression);
    void compileVariable(const Token& name);
    void compileAssignment(const AssignExpression& expression);
    void compileCall(const CallExpression& expression);
    void emitFunction(const std::string& name, const std::vector<Token>& parameters,
                      const std::vector<StatementPtr>& body, std::size_t line);
    std::pair<FunctionPtr, std::vector<UpvalueDescriptor>> compileFunction(
        const std::string& name, const std::vector<Token>& parameters,
        const std::vector<StatementPtr>& body, std::size_t line);
    void beginScope();
    void endScope(std::size_t line);
    std::uint16_t declareGlobal(const Token& name, bool isMutable);
    std::uint16_t declareLocal(const Token& name, bool isMutable);
    void markInitialized(const Token& name);
    int resolveLocal(const Token& name) const;
    int resolveUpvalue(const Token& name);
    int addUpvalue(std::uint16_t index, bool isLocal, bool isMutable,
                   std::size_t line);
    Global& resolveGlobal(const Token& name);
    const Global& resolveGlobal(const Token& name) const;
    Compiler& rootCompiler();
    const Compiler& rootCompiler() const;
    void emitConstant(const Value& value, std::size_t line);
    void emitOp(OpCode opCode, std::size_t line);
    void emitShort(std::uint16_t value, std::size_t line);
    std::size_t emitJump(OpCode opCode, std::size_t line);
    void patchJump(std::size_t operandOffset, std::size_t line);
    void emitLoop(std::size_t loopStart, std::size_t line);

    Chunk chunk_;
    std::vector<Local> locals_;
    std::unordered_map<std::string, Global> globals_;
    std::vector<UpvalueDescriptor> upvalues_;
    int scopeDepth_ = 0;
    Compiler* enclosing_ = nullptr;
    std::string functionName_;
};

}
