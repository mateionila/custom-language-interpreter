#include "chunk.hpp"

#include <iomanip>
#include <limits>
#include <ostream>
#include <stdexcept>
#include <string>

namespace lox {

void Chunk::writeByte(std::uint8_t byte, std::size_t line) {
    code_.push_back(byte);
    lines_.push_back(line);
}

void Chunk::writeOp(OpCode opCode, std::size_t line) {
    writeByte(static_cast<std::uint8_t>(opCode), line);
}

std::uint16_t Chunk::addConstant(Value value) {
    if (constants_.size() > std::numeric_limits<std::uint16_t>::max()) {
        throw std::length_error("Too many constants in one chunk.");
    }
    constants_.push_back(std::move(value));
    return static_cast<std::uint16_t>(constants_.size() - 1);
}

const std::vector<std::uint8_t>& Chunk::code() const noexcept {
    return code_;
}

const std::vector<Value>& Chunk::constants() const noexcept {
    return constants_;
}

std::size_t Chunk::lineAt(std::size_t offset) const {
    if (offset >= lines_.size()) {
        throw std::out_of_range("Bytecode offset has no source line.");
    }
    return lines_[offset];
}

namespace {

std::size_t simpleInstruction(std::string_view name, std::size_t offset,
                              std::ostream& output) {
    output << name << '\n';
    return offset + 1;
}

std::size_t constantInstruction(const Chunk& chunk, std::size_t offset,
                                std::ostream& output) {
    if (offset + 2 >= chunk.code().size()) {
        output << "OP_CONSTANT <truncated>\n";
        return chunk.code().size();
    }
    const std::uint16_t index = static_cast<std::uint16_t>(
        static_cast<std::uint16_t>(chunk.code()[offset + 1]) << 8U |
        chunk.code()[offset + 2]);
    output << std::left << std::setw(20) << "OP_CONSTANT" << std::right << std::setw(5)
           << index << " '";
    if (index < chunk.constants().size()) {
        output << chunk.constants()[index];
    } else {
        output << "<invalid>";
    }
    output << "'\n";
    return offset + 3;
}

}

void disassembleChunk(const Chunk& chunk, std::string_view name, std::ostream& output) {
    output << "== " << name << " ==\n";
    for (std::size_t offset = 0; offset < chunk.code().size();) {
        offset = disassembleInstruction(chunk, offset, output);
    }
}

std::size_t disassembleInstruction(const Chunk& chunk, std::size_t offset,
                                   std::ostream& output) {
    output << std::setfill('0') << std::setw(4) << offset << std::setfill(' ') << ' ';
    if (offset > 0 && chunk.lineAt(offset) == chunk.lineAt(offset - 1)) {
        output << "   | ";
    } else {
        output << std::setw(4) << chunk.lineAt(offset) << ' ';
    }

    const auto instruction = static_cast<OpCode>(chunk.code()[offset]);
    switch (instruction) {
        case OpCode::Constant:
            return constantInstruction(chunk, offset, output);
        case OpCode::Nil:
            return simpleInstruction("OP_NIL", offset, output);
        case OpCode::True:
            return simpleInstruction("OP_TRUE", offset, output);
        case OpCode::False:
            return simpleInstruction("OP_FALSE", offset, output);
        case OpCode::Equal:
            return simpleInstruction("OP_EQUAL", offset, output);
        case OpCode::Greater:
            return simpleInstruction("OP_GREATER", offset, output);
        case OpCode::Less:
            return simpleInstruction("OP_LESS", offset, output);
        case OpCode::Add:
            return simpleInstruction("OP_ADD", offset, output);
        case OpCode::Subtract:
            return simpleInstruction("OP_SUBTRACT", offset, output);
        case OpCode::Multiply:
            return simpleInstruction("OP_MULTIPLY", offset, output);
        case OpCode::Divide:
            return simpleInstruction("OP_DIVIDE", offset, output);
        case OpCode::Not:
            return simpleInstruction("OP_NOT", offset, output);
        case OpCode::Negate:
            return simpleInstruction("OP_NEGATE", offset, output);
        case OpCode::Positive:
            return simpleInstruction("OP_POSITIVE", offset, output);
        case OpCode::Print:
            return simpleInstruction("OP_PRINT", offset, output);
        case OpCode::Pop:
            return simpleInstruction("OP_POP", offset, output);
        case OpCode::Return:
            return simpleInstruction("OP_RETURN", offset, output);
    }
    return simpleInstruction("OP_UNKNOWN", offset, output);
}

}
