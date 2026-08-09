#pragma once

#include "chunk.hpp"
#include "value.hpp"

#include <cstddef>
#include <iosfwd>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace custom_lang {

struct RuntimeStackEntry {
    std::string function;
    std::size_t line;
};

class RuntimeError : public std::runtime_error {
public:
    RuntimeError(std::size_t line, const std::string& message);

    std::size_t line() const noexcept;
    const std::vector<RuntimeStackEntry>& stackTrace() const noexcept;
    void setStackTrace(std::vector<RuntimeStackEntry> stackTrace);

private:
    std::size_t line_;
    std::vector<RuntimeStackEntry> stackTrace_;
};

class VM {
public:
    Value execute(const Chunk& chunk, std::ostream& output);
    std::size_t stackSize() const noexcept;

private:
    struct CallFrame {
        ClosurePtr closure;
        std::size_t instructionPointer;
        std::size_t instructionOffset;
        std::size_t slotStart;
        bool isScript;
    };

    std::uint16_t readShort(CallFrame& frame, std::size_t line) const;
    Value pop(std::size_t line);
    const Value& peek(std::size_t distance, std::size_t line) const;
    void push(Value value);
    void resetStack();
    void requireNumbers(std::size_t line) const;
    void requireBoolean(std::size_t line) const;
    void callValue(const Value& callee, std::uint16_t argumentCount, std::size_t line,
                   std::ostream& output);
    void callClosure(const ClosurePtr& closure, std::uint16_t argumentCount,
                     std::size_t line);
    void callNative(const NativeFunctionPtr& native, std::uint16_t argumentCount,
                    std::size_t line, std::ostream& output);
    std::shared_ptr<Upvalue> captureUpvalue(std::size_t stackIndex);
    void closeUpvalues(std::size_t lastIndex);
    Value& upvalueValue(const std::shared_ptr<Upvalue>& upvalue, std::size_t line);
    std::vector<RuntimeStackEntry> buildStackTrace() const;

    std::vector<Value> stack_;
    std::vector<Value> globals_;
    std::vector<CallFrame> frames_;
    std::vector<std::shared_ptr<Upvalue>> openUpvalues_;
};

}
