#include "chunk.hpp"
#include "compiler.hpp"
#include "lexer.hpp"
#include "parser.hpp"
#include "value.hpp"
#include "vm.hpp"

#include <cmath>
#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

struct Execution {
    lox::Value result;
    std::string output;
};

lox::Chunk compileSource(const std::string& source) {
    lox::Lexer lexer(source);
    lox::Parser parser(lexer.tokenize());
    lox::Program program = parser.parse();
    lox::Compiler compiler;
    return compiler.compile(program);
}

Execution executeSource(const std::string& source) {
    const lox::Chunk chunk = compileSource(source);
    std::ostringstream output;
    lox::VM vm;
    return Execution{vm.execute(chunk, output), output.str()};
}

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void requireNumber(const lox::Value& value, double expected) {
    require(std::holds_alternative<double>(value), "Expected a number result.");
    require(std::abs(std::get<double>(value) - expected) < 1e-12,
            "Unexpected number result.");
}

void testLiteralTypes() {
    requireNumber(executeSource("12.5;").result, 12.5);
    require(std::get<bool>(executeSource("true;").result), "Expected true.");
    require(!std::get<bool>(executeSource("false;").result), "Expected false.");
    require(lox::isNil(executeSource("nil;").result), "Expected nil.");

    const Execution printed = executeSource("print nil; print true; print false; print 2;");
    require(printed.output == "nil\ntrue\nfalse\n2\n", "Literal printing differs from Lox.");
    require(executeSource("print 0.1;").output == "0.1\n",
            "Number printing must use the shortest representation.");
}

void testOperatorPrecedence() {
    const Execution execution = executeSource("1 + 2 * 3 == 7;");
    require(std::get<bool>(execution.result), "Operator precedence is incorrect.");
    requireNumber(executeSource("(1 + 2) * 3;").result, 9.0);
}

void testArithmeticComparisonAndEquality() {
    requireNumber(executeSource("7 / 2 + 3 * 4 - 1;").result, 14.5);
    require(std::get<bool>(executeSource("3 < 4;").result), "Less comparison failed.");
    require(std::get<bool>(executeSource("4 >= 4;").result),
            "Greater-equal comparison failed.");
    require(std::get<bool>(executeSource("nil == nil;").result), "Nil equality failed.");
    require(!std::get<bool>(executeSource("true == 1;").result),
            "Lox equality must not coerce types.");
    require(std::get<bool>(executeSource("!nil;").result), "Nil must be falsey.");
    require(!std::get<bool>(executeSource("!0;").result), "Numbers must be truthy.");
    requireNumber(executeSource("+-3;").result, -3.0);
}

void testExpressionStatementStackBalance() {
    const Execution execution = executeSource("1 + 1; 2 + 2; 3 + 3;");
    requireNumber(execution.result, 6.0);
}

void testInvalidOperandTypes() {
    const lox::Chunk chunk = compileSource("\ntrue + 1;");
    std::ostringstream output;
    lox::VM vm;
    try {
        vm.execute(chunk, output);
        throw std::runtime_error("Expected an invalid operand runtime error.");
    } catch (const lox::RuntimeError& error) {
        require(error.line() == 2, "Runtime error has the wrong source line.");
        require(std::string(error.what()) == "Operands must be numbers.",
                "Runtime error has the wrong message.");
        require(vm.stackSize() == 0, "VM stack was not reset after a runtime error.");
    }
}

void testStackUnderflowProtection() {
    lox::Chunk chunk;
    chunk.writeOp(lox::OpCode::Pop, 9);
    chunk.writeOp(lox::OpCode::Return, 9);
    std::ostringstream output;
    lox::VM vm;
    try {
        vm.execute(chunk, output);
        throw std::runtime_error("Expected stack underflow.");
    } catch (const lox::RuntimeError& error) {
        require(error.line() == 9, "Stack error has the wrong source line.");
        require(std::string(error.what()) == "Stack underflow.",
                "Stack error has the wrong message.");
        require(vm.stackSize() == 0, "VM stack was not reset after underflow.");
    }
}

void testCompileErrorLine() {
    try {
        compileSource("\nprint (1 + 2;");
        throw std::runtime_error("Expected a parse error.");
    } catch (const lox::ParseError& error) {
        require(error.line() == 2, "Compile error has the wrong source line.");
        require(std::string(error.what()) == "Expected ')' after expression.",
                "Compile error has the wrong message.");
    }
}

void testFixedDisassembly() {
    lox::Chunk chunk;
    const std::uint16_t constant = chunk.addConstant(1.2);
    chunk.writeOp(lox::OpCode::Constant, 123);
    chunk.writeByte(static_cast<std::uint8_t>(constant >> 8U), 123);
    chunk.writeByte(static_cast<std::uint8_t>(constant & 0xffU), 123);
    chunk.writeOp(lox::OpCode::Negate, 123);
    chunk.writeOp(lox::OpCode::Return, 123);

    std::ostringstream output;
    lox::disassembleChunk(chunk, "test chunk", output);
    const std::string expected =
        "== test chunk ==\n"
        "0000  123 OP_CONSTANT             0 '1.2'\n"
        "0003    | OP_NEGATE\n"
        "0004    | OP_RETURN\n";
    require(output.str() == expected, "Fixed chunk disassembly changed:\n" + output.str());
}

}

int main() {
    const std::vector<std::pair<std::string, std::function<void()>>> tests{
        {"literal types", testLiteralTypes},
        {"operator precedence", testOperatorPrecedence},
        {"arithmetic comparison and equality", testArithmeticComparisonAndEquality},
        {"expression statement stack balance", testExpressionStatementStackBalance},
        {"invalid operand types", testInvalidOperandTypes},
        {"stack underflow protection", testStackUnderflowProtection},
        {"compile error line", testCompileErrorLine},
        {"fixed disassembly", testFixedDisassembly},
    };

    int failures = 0;
    for (const auto& [name, test] : tests) {
        try {
            test();
            std::cout << "PASS " << name << '\n';
        } catch (const std::exception& error) {
            ++failures;
            std::cerr << "FAIL " << name << ": " << error.what() << '\n';
        }
    }
    return failures == 0 ? 0 : 1;
}
