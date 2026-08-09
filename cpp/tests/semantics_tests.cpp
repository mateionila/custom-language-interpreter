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

custom_lang::Chunk compileSource(const std::string& source) {
    custom_lang::Lexer lexer(source);
    custom_lang::Parser parser(lexer.tokenize());
    custom_lang::Program program = parser.parse();
    custom_lang::Compiler compiler;
    return compiler.compile(program);
}

custom_lang::Value executeSource(const std::string& source) {
    const custom_lang::Chunk chunk = compileSource(source);
    std::ostringstream output;
    custom_lang::VM vm;
    custom_lang::Value result = vm.execute(chunk, output);
    if (!output.str().empty()) {
        throw std::runtime_error("Execution produced unexpected output.");
    }
    if (vm.stackSize() != 0) {
        throw std::runtime_error("Execution left values on the VM stack.");
    }
    return result;
}

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void requireNumber(const custom_lang::Value& value, double expected) {
    require(std::holds_alternative<double>(value), "Expected a number result.");
    require(std::abs(std::get<double>(value) - expected) < 1e-12,
            "Unexpected number result.");
}

void requireCompileError(const std::string& source, const std::string& expected) {
    try {
        compileSource(source);
    } catch (const custom_lang::CompileError& error) {
        require(std::string(error.what()).find(expected) != std::string::npos,
                "Unexpected compile error: " + std::string(error.what()));
        return;
    }
    throw std::runtime_error("Expected a compile error.");
}

void requireRuntimeError(const std::string& source, const std::string& expected) {
    const custom_lang::Chunk chunk = compileSource(source);
    std::ostringstream output;
    custom_lang::VM vm;
    try {
        vm.execute(chunk, output);
    } catch (const custom_lang::RuntimeError& error) {
        require(std::string(error.what()).find(expected) != std::string::npos,
                "Unexpected runtime error: " + std::string(error.what()));
        require(vm.stackSize() == 0, "Runtime error did not reset the stack.");
        return;
    }
    throw std::runtime_error("Expected a runtime error.");
}

void testImmutableBindings() {
    requireNumber(executeSource("let value = 3; value;"), 3.0);
    requireCompileError("let value = 1; value = 2;", "immutable binding 'value'");
    requireCompileError("{ let value = 1; value = 2; }", "immutable binding 'value'");
}

void testMutableBindings() {
    requireNumber(executeSource("var value = 1; value = value + 2; value;"), 3.0);
    requireNumber(executeSource("var value = 1; value = 4;"), 4.0);
    requireNumber(executeSource(
        "var result = 0; { var value = 1; value = 4; result = value; } result;"),
        4.0);
}

void testDeclarationRules() {
    requireCompileError("let value = 1; var value = 2;", "Duplicate declaration");
    requireCompileError("{ let value = 1; var value = 2; }", "Duplicate declaration");
    requireCompileError("value; let value = 1;", "Undefined binding 'value'");
    requireCompileError("let value = value;", "binding in its initializer");
    requireCompileError("missing = 1;", "Undefined binding 'missing'");
    requireCompileError("return 1;", "Cannot return from top-level code");
}

void testShadowing() {
    requireNumber(executeSource(
        "let value = 1; var result = 0; "
        "{ let value = value + 1; { let value = 5; result = value; } } result;"),
        5.0);
    requireNumber(executeSource("let nil = 3; nil;"), 3.0);
}

void testBranches() {
    requireNumber(executeSource(
        "var result = 0; if (true) { result = 1; } else { result = 2; } result;"),
        1.0);
    requireNumber(executeSource(
        "var result = 0; if (false) { result = 1; } else { result = 2; } result;"),
        2.0);
    requireRuntimeError("if (1) {}", "Expected boolean value");
}

void testLoops() {
    requireNumber(executeSource("var value = 0; while (false) { value = 1; } value;"), 0.0);
    requireNumber(executeSource(
        "var value = 0; var running = true; "
        "while (running) { value = value + 1; running = false; } value;"),
        1.0);
    requireNumber(executeSource("var value = 0; while (value < 3) { value = value + 1; } value;"),
                  3.0);
    requireNumber(executeSource(
        "var outer = 0; var total = 0; "
        "while (outer < 3) { var inner = 0; while (inner < 2) { "
        "total = total + 1; inner = inner + 1; } outer = outer + 1; } total;"),
        6.0);
    requireRuntimeError("while (none) {}", "Expected boolean value");
}

void testLogicalOperators() {
    requireNumber(executeSource(
        "var marker = 0; false && ((marker = 1) == 1); marker;"),
        0.0);
    requireNumber(executeSource(
        "var marker = 0; true || ((marker = 1) == 1); marker;"),
        0.0);
    requireNumber(executeSource(
        "var marker = 0; false || ((marker = 2) == 2); marker;"),
        2.0);
    requireRuntimeError("1 && true;", "Expected boolean value");
    requireRuntimeError("false || none;", "Expected boolean value");
    requireRuntimeError("!1;", "Expected boolean value");
}

void testStrictArithmetic() {
    requireRuntimeError("true + 1;", "Operands must be numbers");
    requireRuntimeError("none * 2;", "Operands must be numbers");
    requireRuntimeError("1 / 0.0;", "Division by zero");
    requireRuntimeError("1 / -0.0;", "Division by zero");
}

}

int main() {
    const std::vector<std::pair<std::string, std::function<void()>>> tests{
        {"immutable bindings", testImmutableBindings},
        {"mutable bindings", testMutableBindings},
        {"declaration rules", testDeclarationRules},
        {"shadowing", testShadowing},
        {"branches", testBranches},
        {"loops", testLoops},
        {"logical operators", testLogicalOperators},
        {"strict arithmetic", testStrictArithmetic},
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
