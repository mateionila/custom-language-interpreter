#include "vm.hpp"

#include <cstdint>
#include <ostream>
#include <utility>

namespace lox {

RuntimeError::RuntimeError(std::size_t line, const std::string& message)
    : std::runtime_error(message), line_(line) {}

std::size_t RuntimeError::line() const noexcept {
    return line_;
}

Value VM::execute(const Chunk& chunk, std::ostream& output) {
    resetStack();
    std::size_t instructionPointer = 0;

    try {
        while (instructionPointer < chunk.code().size()) {
            const std::size_t instructionOffset = instructionPointer;
            const std::size_t line = chunk.lineAt(instructionOffset);
            const auto instruction =
                static_cast<OpCode>(chunk.code()[instructionPointer++]);

            switch (instruction) {
                case OpCode::Constant: {
                    if (instructionPointer + 1 >= chunk.code().size()) {
                        throw RuntimeError(line, "Truncated constant instruction.");
                    }
                    const std::uint16_t index = static_cast<std::uint16_t>(
                        static_cast<std::uint16_t>(chunk.code()[instructionPointer]) << 8U |
                        chunk.code()[instructionPointer + 1]);
                    instructionPointer += 2;
                    if (index >= chunk.constants().size()) {
                        throw RuntimeError(line, "Invalid constant index.");
                    }
                    push(chunk.constants()[index]);
                    break;
                }
                case OpCode::Nil:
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
                    push(left / right);
                    break;
                }
                case OpCode::Not:
                    push(!isTruthy(pop(line)));
                    break;
                case OpCode::Negate: {
                    if (!std::holds_alternative<double>(peek(0, line))) {
                        throw RuntimeError(line, "Operand must be a number.");
                    }
                    push(-std::get<double>(pop(line)));
                    break;
                }
                case OpCode::Positive: {
                    if (!std::holds_alternative<double>(peek(0, line))) {
                        throw RuntimeError(line, "Operand must be a number.");
                    }
                    const Value value = pop(line);
                    push(value);
                    break;
                }
                case OpCode::Print:
                    output << pop(line) << '\n';
                    break;
                case OpCode::Pop:
                    pop(line);
                    break;
                case OpCode::Return: {
                    if (stack_.size() > 1) {
                        throw RuntimeError(line, "Stack imbalance at return.");
                    }
                    Value result = std::monostate{};
                    if (!stack_.empty()) {
                        result = pop(line);
                    }
                    resetStack();
                    return result;
                }
                default:
                    throw RuntimeError(line, "Unknown opcode.");
            }
        }
        throw RuntimeError(chunk.code().empty() ? 1 : chunk.lineAt(chunk.code().size() - 1),
                           "Chunk ended without a return instruction.");
    } catch (...) {
        resetStack();
        throw;
    }
}

std::size_t VM::stackSize() const noexcept {
    return stack_.size();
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

}
