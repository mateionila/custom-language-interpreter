#pragma once

#include "chunk.hpp"
#include "value.hpp"

#include <cstddef>
#include <iosfwd>
#include <stdexcept>
#include <string>
#include <vector>

namespace lox {

class RuntimeError : public std::runtime_error {
public:
    RuntimeError(std::size_t line, const std::string& message);

    std::size_t line() const noexcept;

private:
    std::size_t line_;
};

class VM {
public:
    Value execute(const Chunk& chunk, std::ostream& output);
    std::size_t stackSize() const noexcept;

private:
    Value pop(std::size_t line);
    const Value& peek(std::size_t distance, std::size_t line) const;
    void push(Value value);
    void resetStack();
    void requireNumbers(std::size_t line) const;

    std::vector<Value> stack_;
};

}
