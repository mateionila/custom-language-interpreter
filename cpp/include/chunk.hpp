#pragma once

#include "value.hpp"

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <string_view>
#include <vector>

namespace lox {

enum class OpCode : std::uint8_t {
    Constant,
    Nil,
    True,
    False,
    Equal,
    Greater,
    Less,
    Add,
    Subtract,
    Multiply,
    Divide,
    Not,
    Negate,
    Positive,
    Print,
    Pop,
    Return,
};

class Chunk {
public:
    void writeByte(std::uint8_t byte, std::size_t line);
    void writeOp(OpCode opCode, std::size_t line);
    std::uint16_t addConstant(Value value);

    const std::vector<std::uint8_t>& code() const noexcept;
    const std::vector<Value>& constants() const noexcept;
    std::size_t lineAt(std::size_t offset) const;

private:
    std::vector<std::uint8_t> code_;
    std::vector<Value> constants_;
    std::vector<std::size_t> lines_;
};

void disassembleChunk(const Chunk& chunk, std::string_view name, std::ostream& output);
std::size_t disassembleInstruction(const Chunk& chunk, std::size_t offset,
                                   std::ostream& output);

}
