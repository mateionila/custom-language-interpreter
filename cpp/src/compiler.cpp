#include "compiler.hpp"

#include "token.hpp"

#include <limits>
#include <utility>

namespace custom_lang {

CompileError::CompileError(std::size_t line, const std::string& message)
    : std::runtime_error(message), line_(line) {}

std::size_t CompileError::line() const noexcept {
    return line_;
}

Compiler::Compiler(Compiler* enclosing, std::string functionName)
    : scopeDepth_(1), enclosing_(enclosing), functionName_(std::move(functionName)) {
    locals_.push_back(Local{functionName_, 0, false, true, false});
}

Chunk Compiler::compile(const Program& program) {
    chunk_ = Chunk{};
    locals_.clear();
    globals_.clear();
    upvalues_.clear();
    scopeDepth_ = 0;
    enclosing_ = nullptr;
    functionName_.clear();
    globals_.emplace("print", Global{0, false, true});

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
    if (const auto* expressionStatement =
            dynamic_cast<const ExpressionStatement*>(&statement)) {
        compileExpression(*expressionStatement->expression);
        if (!preserveResult) {
            emitOp(OpCode::Pop, expressionStatement->line);
        }
        return;
    }
    if (const auto* declaration = dynamic_cast<const VariableDeclaration*>(&statement)) {
        compileVariableDeclaration(*declaration);
        return;
    }
    if (const auto* block = dynamic_cast<const BlockStatement*>(&statement)) {
        compileBlock(*block);
        return;
    }
    if (const auto* ifStatement = dynamic_cast<const IfStatement*>(&statement)) {
        compileIf(*ifStatement);
        return;
    }
    if (const auto* whileStatement = dynamic_cast<const WhileStatement*>(&statement)) {
        compileWhile(*whileStatement);
        return;
    }
    if (const auto* returnStatement = dynamic_cast<const ReturnStatement*>(&statement)) {
        compileReturn(*returnStatement);
        return;
    }
    if (const auto* function = dynamic_cast<const FunctionDeclaration*>(&statement)) {
        compileFunctionDeclaration(*function);
        return;
    }
    throw CompileError(statement.line, "Unsupported statement.");
}

void Compiler::compileExpression(const Expression& expression) {
    if (const auto* literal = dynamic_cast<const LiteralExpression*>(&expression)) {
        if (isNone(literal->value)) {
            emitOp(OpCode::None, literal->line);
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
    if (const auto* variable = dynamic_cast<const VariableExpression*>(&expression)) {
        compileVariable(variable->name);
        return;
    }
    if (const auto* assignment = dynamic_cast<const AssignExpression*>(&expression)) {
        compileAssignment(*assignment);
        return;
    }
    if (const auto* logical = dynamic_cast<const LogicalExpression*>(&expression)) {
        compileLogical(*logical);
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
    if (const auto* call = dynamic_cast<const CallExpression*>(&expression)) {
        compileCall(*call);
        return;
    }
    if (const auto* function = dynamic_cast<const FunctionExpression*>(&expression)) {
        emitFunction("", function->parameters, function->body, function->line);
        return;
    }
    throw CompileError(expression.line, "Unsupported expression.");
}

void Compiler::compileFunctionDeclaration(const FunctionDeclaration& declaration) {
    if (scopeDepth_ == 0) {
        const std::uint16_t slot = declareGlobal(declaration.name, false);
        markInitialized(declaration.name);
        emitFunction(declaration.name.lexeme, declaration.parameters, declaration.body,
                     declaration.line);
        emitOp(OpCode::DefineGlobal, declaration.line);
        emitShort(slot, declaration.line);
        return;
    }

    declareLocal(declaration.name, false);
    markInitialized(declaration.name);
    emitFunction(declaration.name.lexeme, declaration.parameters, declaration.body,
                 declaration.line);
}

void Compiler::compileVariableDeclaration(const VariableDeclaration& declaration) {
    if (scopeDepth_ == 0) {
        const std::uint16_t slot = declareGlobal(declaration.name, declaration.isMutable);
        compileExpression(*declaration.initializer);
        markInitialized(declaration.name);
        emitOp(OpCode::DefineGlobal, declaration.line);
        emitShort(slot, declaration.line);
        return;
    }

    declareLocal(declaration.name, declaration.isMutable);
    compileExpression(*declaration.initializer);
    markInitialized(declaration.name);
}

void Compiler::compileBlock(const BlockStatement& block) {
    beginScope();
    for (const auto& statement : block.statements) {
        compileStatement(*statement, false);
    }
    endScope(block.line);
}

void Compiler::compileIf(const IfStatement& statement) {
    compileExpression(*statement.condition);
    emitOp(OpCode::CheckBool, statement.condition->line);
    const std::size_t thenJump = emitJump(OpCode::JumpIfFalse, statement.line);
    emitOp(OpCode::Pop, statement.line);
    compileStatement(*statement.thenBranch, false);

    const std::size_t elseJump = emitJump(OpCode::Jump, statement.line);
    patchJump(thenJump, statement.line);
    emitOp(OpCode::Pop, statement.line);
    if (statement.elseBranch != nullptr) {
        compileStatement(*statement.elseBranch, false);
    }
    patchJump(elseJump, statement.line);
}

void Compiler::compileWhile(const WhileStatement& statement) {
    const std::size_t loopStart = chunk_.code().size();
    compileExpression(*statement.condition);
    emitOp(OpCode::CheckBool, statement.condition->line);
    const std::size_t exitJump = emitJump(OpCode::JumpIfFalse, statement.line);
    emitOp(OpCode::Pop, statement.line);
    compileStatement(*statement.body, false);
    emitLoop(loopStart, statement.line);
    patchJump(exitJump, statement.line);
    emitOp(OpCode::Pop, statement.line);
}

void Compiler::compileReturn(const ReturnStatement& statement) {
    if (enclosing_ == nullptr) {
        throw CompileError(statement.line, "Cannot return from top-level code.");
    }
    if (statement.value != nullptr) {
        compileExpression(*statement.value);
    } else {
        emitOp(OpCode::None, statement.line);
    }
    emitOp(OpCode::Return, statement.line);
}

void Compiler::compileLogical(const LogicalExpression& expression) {
    compileExpression(*expression.left);
    emitOp(OpCode::CheckBool, expression.left->line);
    const OpCode jump = expression.operatorToken.type == TokenType::AndAnd
                            ? OpCode::JumpIfFalse
                            : OpCode::JumpIfTrue;
    const std::size_t endJump = emitJump(jump, expression.line);
    emitOp(OpCode::Pop, expression.line);
    compileExpression(*expression.right);
    emitOp(OpCode::CheckBool, expression.right->line);
    patchJump(endJump, expression.line);
}

void Compiler::compileVariable(const Token& name) {
    const int local = resolveLocal(name);
    if (local >= 0) {
        emitOp(OpCode::GetLocal, name.line);
        emitShort(static_cast<std::uint16_t>(local), name.line);
        return;
    }
    const int upvalue = resolveUpvalue(name);
    if (upvalue >= 0) {
        emitOp(OpCode::GetUpvalue, name.line);
        emitShort(static_cast<std::uint16_t>(upvalue), name.line);
        return;
    }
    const Global& global = resolveGlobal(name);
    if (!global.initialized) {
        throw CompileError(name.line, "Cannot read binding in its initializer.");
    }
    emitOp(OpCode::GetGlobal, name.line);
    emitShort(global.slot, name.line);
}

void Compiler::compileAssignment(const AssignExpression& expression) {
    const int local = resolveLocal(expression.name);
    if (local >= 0) {
        if (!locals_[static_cast<std::size_t>(local)].isMutable) {
            throw CompileError(expression.line,
                               "Cannot assign to immutable binding '" +
                                   expression.name.lexeme + "'.");
        }
        compileExpression(*expression.value);
        emitOp(OpCode::SetLocal, expression.line);
        emitShort(static_cast<std::uint16_t>(local), expression.line);
        return;
    }

    const int upvalue = resolveUpvalue(expression.name);
    if (upvalue >= 0) {
        const UpvalueDescriptor& descriptor =
            upvalues_[static_cast<std::size_t>(upvalue)];
        if (!descriptor.isMutable) {
            throw CompileError(expression.line,
                               "Cannot assign to immutable binding '" +
                                   expression.name.lexeme + "'.");
        }
        compileExpression(*expression.value);
        emitOp(OpCode::SetUpvalue, expression.line);
        emitShort(static_cast<std::uint16_t>(upvalue), expression.line);
        return;
    }

    const Global& global = resolveGlobal(expression.name);
    if (!global.initialized) {
        throw CompileError(expression.line, "Cannot assign binding in its initializer.");
    }
    if (!global.isMutable) {
        throw CompileError(expression.line,
                           "Cannot assign to immutable binding '" +
                               expression.name.lexeme + "'.");
    }
    const std::uint16_t slot = global.slot;
    compileExpression(*expression.value);
    emitOp(OpCode::SetGlobal, expression.line);
    emitShort(slot, expression.line);
}

void Compiler::compileCall(const CallExpression& expression) {
    if (expression.arguments.size() > std::numeric_limits<std::uint16_t>::max()) {
        throw CompileError(expression.line, "Too many call arguments.");
    }
    compileExpression(*expression.callee);
    for (const auto& argument : expression.arguments) {
        compileExpression(*argument);
    }
    emitOp(OpCode::Call, expression.line);
    emitShort(static_cast<std::uint16_t>(expression.arguments.size()), expression.line);
}

void Compiler::emitFunction(const std::string& name, const std::vector<Token>& parameters,
                            const std::vector<StatementPtr>& body, std::size_t line) {
    auto [function, upvalues] = compileFunction(name, parameters, body, line);
    std::uint16_t constant;
    try {
        constant = chunk_.addConstant(function);
    } catch (const std::length_error& error) {
        throw CompileError(line, error.what());
    }
    emitOp(OpCode::Closure, line);
    emitShort(constant, line);
    for (const UpvalueDescriptor& upvalue : upvalues) {
        chunk_.writeByte(upvalue.isLocal ? 1 : 0, line);
        emitShort(upvalue.index, line);
    }
}

std::pair<FunctionPtr, std::vector<Compiler::UpvalueDescriptor>> Compiler::compileFunction(
    const std::string& name, const std::vector<Token>& parameters,
    const std::vector<StatementPtr>& body, std::size_t line) {
    if (parameters.size() > std::numeric_limits<std::uint16_t>::max()) {
        throw CompileError(line, "Too many function parameters.");
    }

    Compiler functionCompiler(this, name);
    for (const Token& parameter : parameters) {
        functionCompiler.declareLocal(parameter, false);
        functionCompiler.markInitialized(parameter);
    }
    for (const auto& statement : body) {
        functionCompiler.compileStatement(*statement, false);
    }
    functionCompiler.emitOp(OpCode::None, line);
    functionCompiler.emitOp(OpCode::Return, line);

    auto function = std::make_shared<Function>();
    function->name = name;
    function->arity = static_cast<std::uint16_t>(parameters.size());
    function->upvalueCount =
        static_cast<std::uint16_t>(functionCompiler.upvalues_.size());
    function->chunk = std::move(functionCompiler.chunk_);
    return {std::move(function), std::move(functionCompiler.upvalues_)};
}

void Compiler::beginScope() {
    ++scopeDepth_;
}

void Compiler::endScope(std::size_t line) {
    --scopeDepth_;
    while (!locals_.empty() && locals_.back().depth > scopeDepth_) {
        emitOp(locals_.back().isCaptured ? OpCode::CloseUpvalue : OpCode::Pop, line);
        locals_.pop_back();
    }
}

std::uint16_t Compiler::declareGlobal(const Token& name, bool isMutable) {
    if (globals_.contains(name.lexeme)) {
        throw CompileError(name.line,
                           "Duplicate declaration of '" + name.lexeme + "'.");
    }
    if (globals_.size() > std::numeric_limits<std::uint16_t>::max()) {
        throw CompileError(name.line, "Too many global bindings.");
    }
    const auto slot = static_cast<std::uint16_t>(globals_.size());
    globals_.emplace(name.lexeme, Global{slot, isMutable, false});
    return slot;
}

std::uint16_t Compiler::declareLocal(const Token& name, bool isMutable) {
    for (auto local = locals_.rbegin(); local != locals_.rend(); ++local) {
        if (local->depth < scopeDepth_ && local->initialized) {
            break;
        }
        if (local->name == name.lexeme) {
            throw CompileError(name.line,
                               "Duplicate declaration of '" + name.lexeme + "'.");
        }
    }
    if (locals_.size() > std::numeric_limits<std::uint16_t>::max()) {
        throw CompileError(name.line, "Too many local bindings.");
    }
    const auto slot = static_cast<std::uint16_t>(locals_.size());
    locals_.push_back(Local{name.lexeme, scopeDepth_, isMutable, false, false});
    return slot;
}

void Compiler::markInitialized(const Token& name) {
    if (scopeDepth_ == 0) {
        globals_.at(name.lexeme).initialized = true;
    } else {
        locals_.back().initialized = true;
    }
}

int Compiler::resolveLocal(const Token& name) const {
    for (std::size_t index = locals_.size(); index > 0; --index) {
        const Local& local = locals_[index - 1];
        if (local.name == name.lexeme) {
            if (!local.initialized) {
                continue;
            }
            return static_cast<int>(index - 1);
        }
    }
    return -1;
}

int Compiler::resolveUpvalue(const Token& name) {
    if (enclosing_ == nullptr) {
        return -1;
    }

    const int local = enclosing_->resolveLocal(name);
    if (local >= 0) {
        Local& captured = enclosing_->locals_[static_cast<std::size_t>(local)];
        captured.isCaptured = true;
        return addUpvalue(static_cast<std::uint16_t>(local), true, captured.isMutable,
                          name.line);
    }

    const int upvalue = enclosing_->resolveUpvalue(name);
    if (upvalue >= 0) {
        const UpvalueDescriptor& captured =
            enclosing_->upvalues_[static_cast<std::size_t>(upvalue)];
        return addUpvalue(static_cast<std::uint16_t>(upvalue), false,
                          captured.isMutable, name.line);
    }
    return -1;
}

int Compiler::addUpvalue(std::uint16_t index, bool isLocal, bool isMutable,
                         std::size_t line) {
    for (std::size_t upvalue = 0; upvalue < upvalues_.size(); ++upvalue) {
        const UpvalueDescriptor& descriptor = upvalues_[upvalue];
        if (descriptor.index == index && descriptor.isLocal == isLocal) {
            return static_cast<int>(upvalue);
        }
    }
    if (upvalues_.size() > std::numeric_limits<std::uint16_t>::max()) {
        throw CompileError(line, "Too many captured bindings.");
    }
    upvalues_.push_back(UpvalueDescriptor{index, isLocal, isMutable});
    return static_cast<int>(upvalues_.size() - 1);
}

Compiler::Global& Compiler::resolveGlobal(const Token& name) {
    Compiler& root = rootCompiler();
    const auto global = root.globals_.find(name.lexeme);
    if (global == root.globals_.end()) {
        throw CompileError(name.line, "Undefined binding '" + name.lexeme + "'.");
    }
    return global->second;
}

const Compiler::Global& Compiler::resolveGlobal(const Token& name) const {
    const Compiler& root = rootCompiler();
    const auto global = root.globals_.find(name.lexeme);
    if (global == root.globals_.end()) {
        throw CompileError(name.line, "Undefined binding '" + name.lexeme + "'.");
    }
    return global->second;
}

Compiler& Compiler::rootCompiler() {
    Compiler* compiler = this;
    while (compiler->enclosing_ != nullptr) {
        compiler = compiler->enclosing_;
    }
    return *compiler;
}

const Compiler& Compiler::rootCompiler() const {
    const Compiler* compiler = this;
    while (compiler->enclosing_ != nullptr) {
        compiler = compiler->enclosing_;
    }
    return *compiler;
}

void Compiler::emitConstant(const Value& value, std::size_t line) {
    std::uint16_t index;
    try {
        index = chunk_.addConstant(value);
    } catch (const std::length_error& error) {
        throw CompileError(line, error.what());
    }
    emitOp(OpCode::Constant, line);
    emitShort(index, line);
}

void Compiler::emitOp(OpCode opCode, std::size_t line) {
    chunk_.writeOp(opCode, line);
}

void Compiler::emitShort(std::uint16_t value, std::size_t line) {
    chunk_.writeByte(static_cast<std::uint8_t>(value >> 8U), line);
    chunk_.writeByte(static_cast<std::uint8_t>(value & 0xffU), line);
}

std::size_t Compiler::emitJump(OpCode opCode, std::size_t line) {
    emitOp(opCode, line);
    const std::size_t operandOffset = chunk_.code().size();
    emitShort(std::numeric_limits<std::uint16_t>::max(), line);
    return operandOffset;
}

void Compiler::patchJump(std::size_t operandOffset, std::size_t line) {
    const std::size_t jump = chunk_.code().size() - operandOffset - 2;
    if (jump > std::numeric_limits<std::uint16_t>::max()) {
        throw CompileError(line, "Jump body is too large.");
    }
    chunk_.patchByte(operandOffset, static_cast<std::uint8_t>(jump >> 8U));
    chunk_.patchByte(operandOffset + 1, static_cast<std::uint8_t>(jump & 0xffU));
}

void Compiler::emitLoop(std::size_t loopStart, std::size_t line) {
    emitOp(OpCode::Loop, line);
    const std::size_t offset = chunk_.code().size() + 2 - loopStart;
    if (offset > std::numeric_limits<std::uint16_t>::max()) {
        throw CompileError(line, "Loop body is too large.");
    }
    emitShort(static_cast<std::uint16_t>(offset), line);
}

}
