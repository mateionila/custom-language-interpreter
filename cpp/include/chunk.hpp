#pragma once

#include "value.hpp"

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace custom_lang {

enum class OpCode : std::uint8_t {
    Constant,
    None,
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
    Pop,
    DefineGlobal,
    GetGlobal,
    SetGlobal,
    GetLocal,
    SetLocal,
    CheckBool,
    Jump,
    JumpIfFalse,
    JumpIfTrue,
    Loop,
    Closure,
    Call,
    GetUpvalue,
    SetUpvalue,
    CloseUpvalue,
    Return,
};

class Chunk {
public:
    void writeByte(std::uint8_t byte, std::size_t line);
    void writeOp(OpCode opCode, std::size_t line);
    void patchByte(std::size_t offset, std::uint8_t byte);
    std::uint16_t addConstant(Value value);

    const std::vector<std::uint8_t>& code() const noexcept;
    const std::vector<Value>& constants() const noexcept;
    std::size_t lineAt(std::size_t offset) const;

private:
    std::vector<std::uint8_t> code_;
    std::vector<Value> constants_;
    std::vector<std::size_t> lines_;
};

struct Function {
    std::string name;
    std::uint16_t arity = 0;
    std::uint16_t upvalueCount = 0;
    Chunk chunk;
};

struct Upvalue {
    std::size_t stackIndex = 0;
    Value closed;
    bool isClosed = false;
};

struct Closure {
    FunctionPtr function;
    std::vector<std::shared_ptr<Upvalue>> upvalues;
};

struct NativeFunction {
    std::string name;
    std::uint16_t arity = 0;
};

void disassembleChunk(const Chunk& chunk, std::string_view name, std::ostream& output);
std::size_t disassembleInstruction(const Chunk& chunk, std::size_t offset,
                                   std::ostream& output);

}
