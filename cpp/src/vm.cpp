#include "vm.hpp"

#include <algorithm>
#include <cstdint>
#include <ostream>
#include <utility>

namespace custom_lang {

RuntimeError::RuntimeError(std::size_t line, const std::string& message)
    : std::runtime_error(message), line_(line) {}

std::size_t RuntimeError::line() const noexcept {
    return line_;
}

const std::vector<RuntimeStackEntry>& RuntimeError::stackTrace() const noexcept {
    return stackTrace_;
}

void RuntimeError::setStackTrace(std::vector<RuntimeStackEntry> stackTrace) {
    stackTrace_ = std::move(stackTrace);
}

Value VM::execute(const Chunk& chunk, std::ostream& output) {
    resetStack();
    globals_.clear();
    frames_.clear();
    openUpvalues_.clear();

    auto nativePrint = std::make_shared<NativeFunction>();
    nativePrint->name = "print";
    nativePrint->arity = 1;
    globals_.push_back(nativePrint);

    auto scriptFunction = std::make_shared<Function>();
    scriptFunction->name = "";
    scriptFunction->chunk = chunk;
    auto scriptClosure = std::make_shared<Closure>();
    scriptClosure->function = std::move(scriptFunction);
    frames_.push_back(CallFrame{std::move(scriptClosure), 0, 0, 0, true});

    try {
        while (!frames_.empty()) {
            CallFrame& frame = frames_.back();
            const Chunk& currentChunk = frame.closure->function->chunk;
            if (frame.instructionPointer >= currentChunk.code().size()) {
                throw RuntimeError(currentChunk.code().empty()
                                       ? 1
                                       : currentChunk.lineAt(currentChunk.code().size() - 1),
                                   "Chunk ended without a return instruction.");
            }

            frame.instructionOffset = frame.instructionPointer;
            const std::size_t line = currentChunk.lineAt(frame.instructionOffset);
            const auto instruction = static_cast<OpCode>(
                currentChunk.code()[frame.instructionPointer++]);

            switch (instruction) {
                case OpCode::Constant: {
                    const std::uint16_t index = readShort(frame, line);
                    if (index >= currentChunk.constants().size()) {
                        throw RuntimeError(line, "Invalid constant index.");
                    }
                    push(currentChunk.constants()[index]);
                    break;
                }
                case OpCode::None:
                    push(std::monostate{});
                    break;
                case OpCode::True:
                    push(true);
                    break;
                case OpCode::False:
                    push(false);
                    break;
                case OpCode::Equal: {
                    const Value right = pop(line);
                    const Value left = pop(line);
                    push(valuesEqual(left, right));
                    break;
                }
                case OpCode::Greater: {
                    requireNumbers(line);
                    const double right = std::get<double>(pop(line));
                    const double left = std::get<double>(pop(line));
                    push(left > right);
                    break;
                }
                case OpCode::Less: {
                    requireNumbers(line);
                    const double right = std::get<double>(pop(line));
                    const double left = std::get<double>(pop(line));
                    push(left < right);
                    break;
                }
                case OpCode::Add: {
                    requireNumbers(line);
                    const double right = std::get<double>(pop(line));
                    const double left = std::get<double>(pop(line));
                    push(left + right);
                    break;
                }
                case OpCode::Subtract: {
                    requireNumbers(line);
                    const double right = std::get<double>(pop(line));
                    const double left = std::get<double>(pop(line));
                    push(left - right);
                    break;
                }
                case OpCode::Multiply: {
                    requireNumbers(line);
                    const double right = std::get<double>(pop(line));
                    const double left = std::get<double>(pop(line));
                    push(left * right);
                    break;
                }
                case OpCode::Divide: {
                    requireNumbers(line);
                    const double right = std::get<double>(pop(line));
                    const double left = std::get<double>(pop(line));
                    if (right == 0.0) {
                        throw RuntimeError(line, "Division by zero.");
                    }
                    push(left / right);
                    break;
                }
                case OpCode::Not:
                    requireBoolean(line);
                    push(!std::get<bool>(pop(line)));
                    break;
                case OpCode::Negate: {
                    if (!std::holds_alternative<double>(peek(0, line))) {
                        throw RuntimeError(line, "Operand must be a number.");
                    }
                    push(-std::get<double>(pop(line)));
                    break;
                }
                case OpCode::Pop:
                    pop(line);
                    break;
                case OpCode::DefineGlobal: {
                    const std::uint16_t slot = readShort(frame, line);
                    if (globals_.size() <= slot) {
                        globals_.resize(static_cast<std::size_t>(slot) + 1);
                    }
                    globals_[slot] = pop(line);
                    break;
                }
                case OpCode::GetGlobal: {
                    const std::uint16_t slot = readShort(frame, line);
                    if (slot >= globals_.size()) {
                        throw RuntimeError(line, "Invalid global slot.");
                    }
                    push(globals_[slot]);
                    break;
                }
                case OpCode::SetGlobal: {
                    const std::uint16_t slot = readShort(frame, line);
                    if (slot >= globals_.size()) {
                        throw RuntimeError(line, "Invalid global slot.");
                    }
                    globals_[slot] = peek(0, line);
                    break;
                }
                case OpCode::GetLocal: {
                    const std::uint16_t slot = readShort(frame, line);
                    const std::size_t stackSlot = frame.slotStart + slot;
                    if (stackSlot >= stack_.size()) {
                        throw RuntimeError(line, "Invalid local slot.");
                    }
                    push(stack_[stackSlot]);
                    break;
                }
                case OpCode::SetLocal: {
                    const std::uint16_t slot = readShort(frame, line);
                    const std::size_t stackSlot = frame.slotStart + slot;
                    if (stackSlot >= stack_.size()) {
                        throw RuntimeError(line, "Invalid local slot.");
                    }
                    stack_[stackSlot] = peek(0, line);
                    break;
                }
                case OpCode::CheckBool:
                    requireBoolean(line);
                    break;
                case OpCode::Jump: {
                    const std::uint16_t offset = readShort(frame, line);
                    if (offset > currentChunk.code().size() - frame.instructionPointer) {
                        throw RuntimeError(line, "Invalid jump target.");
                    }
                    frame.instructionPointer += offset;
                    break;
                }
                case OpCode::JumpIfFalse: {
                    const std::uint16_t offset = readShort(frame, line);
                    requireBoolean(line);
                    if (!std::get<bool>(peek(0, line))) {
                        if (offset > currentChunk.code().size() - frame.instructionPointer) {
                            throw RuntimeError(line, "Invalid jump target.");
                        }
                        frame.instructionPointer += offset;
                    }
                    break;
                }
                case OpCode::JumpIfTrue: {
                    const std::uint16_t offset = readShort(frame, line);
                    requireBoolean(line);
                    if (std::get<bool>(peek(0, line))) {
                        if (offset > currentChunk.code().size() - frame.instructionPointer) {
                            throw RuntimeError(line, "Invalid jump target.");
                        }
                        frame.instructionPointer += offset;
                    }
                    break;
                }
                case OpCode::Loop: {
                    const std::uint16_t offset = readShort(frame, line);
                    if (offset > frame.instructionPointer) {
                        throw RuntimeError(line, "Invalid loop target.");
                    }
                    frame.instructionPointer -= offset;
                    break;
                }
                case OpCode::Closure: {
                    const std::uint16_t index = readShort(frame, line);
                    if (index >= currentChunk.constants().size() ||
                        !std::holds_alternative<FunctionPtr>(currentChunk.constants()[index])) {
                        throw RuntimeError(line, "Invalid function constant.");
                    }
                    auto closure = std::make_shared<Closure>();
                    closure->function = std::get<FunctionPtr>(currentChunk.constants()[index]);
                    closure->upvalues.reserve(closure->function->upvalueCount);
                    for (std::uint16_t upvalue = 0;
                         upvalue < closure->function->upvalueCount; ++upvalue) {
                        if (frame.instructionPointer >= currentChunk.code().size()) {
                            throw RuntimeError(line, "Truncated closure instruction.");
                        }
                        const bool isLocal =
                            currentChunk.code()[frame.instructionPointer++] != 0;
                        const std::uint16_t slot = readShort(frame, line);
                        if (isLocal) {
                            const std::size_t stackSlot = frame.slotStart + slot;
                            if (stackSlot >= stack_.size()) {
                                throw RuntimeError(line, "Invalid captured local slot.");
                            }
                            closure->upvalues.push_back(captureUpvalue(stackSlot));
                        } else {
                            if (slot >= frame.closure->upvalues.size()) {
                                throw RuntimeError(line, "Invalid captured upvalue slot.");
                            }
                            closure->upvalues.push_back(frame.closure->upvalues[slot]);
                        }
                    }
                    push(std::move(closure));
                    break;
                }
                case OpCode::Call: {
                    const std::uint16_t argumentCount = readShort(frame, line);
                    const Value callee = peek(argumentCount, line);
                    callValue(callee, argumentCount, line, output);
                    break;
                }
                case OpCode::GetUpvalue: {
                    const std::uint16_t slot = readShort(frame, line);
                    if (slot >= frame.closure->upvalues.size()) {
                        throw RuntimeError(line, "Invalid upvalue slot.");
                    }
                    push(upvalueValue(frame.closure->upvalues[slot], line));
                    break;
                }
                case OpCode::SetUpvalue: {
                    const std::uint16_t slot = readShort(frame, line);
                    if (slot >= frame.closure->upvalues.size()) {
                        throw RuntimeError(line, "Invalid upvalue slot.");
                    }
                    upvalueValue(frame.closure->upvalues[slot], line) = peek(0, line);
                    break;
                }
                case OpCode::CloseUpvalue:
                    if (stack_.empty()) {
                        throw RuntimeError(line, "Stack underflow.");
                    }
                    closeUpvalues(stack_.size() - 1);
                    pop(line);
                    break;
                case OpCode::Return: {
                    const CallFrame finished = frame;
                    if (finished.isScript) {
                        if (stack_.size() > 1) {
                            throw RuntimeError(line, "Stack imbalance at return.");
                        }
                        Value result = std::monostate{};
                        if (!stack_.empty()) {
                            result = pop(line);
                        }
                        closeUpvalues(0);
                        frames_.pop_back();
                        resetStack();
                        return result;
                    }

                    const Value result = pop(line);
                    closeUpvalues(finished.slotStart);
                    stack_.resize(finished.slotStart);
                    frames_.pop_back();
                    push(result);
                    break;
                }
                default:
                    throw RuntimeError(line, "Unknown opcode.");
            }
        }
        throw RuntimeError(1, "Execution ended without a script frame.");
    } catch (RuntimeError& error) {
        if (error.stackTrace().empty()) {
            error.setStackTrace(buildStackTrace());
        }
        resetStack();
        globals_.clear();
        frames_.clear();
        openUpvalues_.clear();
        throw;
    } catch (...) {
        resetStack();
        globals_.clear();
        frames_.clear();
        openUpvalues_.clear();
        throw;
    }
}

std::size_t VM::stackSize() const noexcept {
    return stack_.size();
}

std::uint16_t VM::readShort(CallFrame& frame, std::size_t line) const {
    const Chunk& chunk = frame.closure->function->chunk;
    if (frame.instructionPointer + 1 >= chunk.code().size()) {
        throw RuntimeError(line, "Truncated bytecode operand.");
    }
    const std::uint16_t value = static_cast<std::uint16_t>(
        static_cast<std::uint16_t>(chunk.code()[frame.instructionPointer]) << 8U |
        chunk.code()[frame.instructionPointer + 1]);
    frame.instructionPointer += 2;
    return value;
}

Value VM::pop(std::size_t line) {
    if (stack_.empty()) {
        throw RuntimeError(line, "Stack underflow.");
    }
    Value value = std::move(stack_.back());
    stack_.pop_back();
    return value;
}

const Value& VM::peek(std::size_t distance, std::size_t line) const {
    if (distance >= stack_.size()) {
        throw RuntimeError(line, "Stack underflow.");
    }
    return stack_[stack_.size() - 1 - distance];
}

void VM::push(Value value) {
    stack_.push_back(std::move(value));
}

void VM::resetStack() {
    stack_.clear();
}

void VM::requireNumbers(std::size_t line) const {
    if (!std::holds_alternative<double>(peek(0, line)) ||
        !std::holds_alternative<double>(peek(1, line))) {
        throw RuntimeError(line, "Operands must be numbers.");
    }
}

void VM::requireBoolean(std::size_t line) const {
    if (!std::holds_alternative<bool>(peek(0, line))) {
        throw RuntimeError(line, "Expected boolean value.");
    }
}

void VM::callValue(const Value& callee, std::uint16_t argumentCount, std::size_t line,
                   std::ostream& output) {
    if (const auto closure = std::get_if<ClosurePtr>(&callee)) {
        callClosure(*closure, argumentCount, line);
        return;
    }
    if (const auto native = std::get_if<NativeFunctionPtr>(&callee)) {
        callNative(*native, argumentCount, line, output);
        return;
    }
    throw RuntimeError(line, "Only functions can be called.");
}

void VM::callClosure(const ClosurePtr& closure, std::uint16_t argumentCount,
                     std::size_t line) {
    if (argumentCount != closure->function->arity) {
        throw RuntimeError(line, "Expected " + std::to_string(closure->function->arity) +
                                     " arguments but got " +
                                     std::to_string(argumentCount) + ".");
    }
    if (frames_.size() >= 1024) {
        throw RuntimeError(line, "Call stack limit exceeded.");
    }
    const std::size_t slotStart = stack_.size() - argumentCount - 1;
    frames_.push_back(CallFrame{closure, 0, 0, slotStart, false});
}

void VM::callNative(const NativeFunctionPtr& native, std::uint16_t argumentCount,
                    std::size_t line, std::ostream& output) {
    if (argumentCount != native->arity) {
        throw RuntimeError(line, "Expected " + std::to_string(native->arity) +
                                     " arguments but got " +
                                     std::to_string(argumentCount) + ".");
    }
    const std::size_t slotStart = stack_.size() - argumentCount - 1;
    if (native->name == "print") {
        output << valueToString(stack_[slotStart + 1]) << '\n';
    } else {
        throw RuntimeError(line, "Unknown native function.");
    }
    stack_.resize(slotStart);
    push(std::monostate{});
}

std::shared_ptr<Upvalue> VM::captureUpvalue(std::size_t stackIndex) {
    for (const auto& upvalue : openUpvalues_) {
        if (!upvalue->isClosed && upvalue->stackIndex == stackIndex) {
            return upvalue;
        }
    }
    auto upvalue = std::make_shared<Upvalue>();
    upvalue->stackIndex = stackIndex;
    openUpvalues_.push_back(upvalue);
    return upvalue;
}

void VM::closeUpvalues(std::size_t lastIndex) {
    auto upvalue = openUpvalues_.begin();
    while (upvalue != openUpvalues_.end()) {
        if (!(*upvalue)->isClosed && (*upvalue)->stackIndex >= lastIndex) {
            if ((*upvalue)->stackIndex < stack_.size()) {
                (*upvalue)->closed = stack_[(*upvalue)->stackIndex];
            }
            (*upvalue)->isClosed = true;
            upvalue = openUpvalues_.erase(upvalue);
        } else {
            ++upvalue;
        }
    }
}

Value& VM::upvalueValue(const std::shared_ptr<Upvalue>& upvalue, std::size_t line) {
    if (upvalue->isClosed) {
        return upvalue->closed;
    }
    if (upvalue->stackIndex >= stack_.size()) {
        throw RuntimeError(line, "Invalid open upvalue.");
    }
    return stack_[upvalue->stackIndex];
}

std::vector<RuntimeStackEntry> VM::buildStackTrace() const {
    std::vector<RuntimeStackEntry> trace;
    trace.reserve(frames_.size());
    for (auto frame = frames_.rbegin(); frame != frames_.rend(); ++frame) {
        const Function& function = *frame->closure->function;
        std::string name;
        if (frame->isScript) {
            name = "<script>";
        } else if (function.name.empty()) {
            name = "<anonymous>";
        } else {
            name = function.name;
        }
        std::size_t line = 1;
        if (!function.chunk.code().empty()) {
            const std::size_t offset =
                std::min(frame->instructionOffset, function.chunk.code().size() - 1);
            line = function.chunk.lineAt(offset);
        }
        trace.push_back(RuntimeStackEntry{std::move(name), line});
    }
    return trace;
}

}
