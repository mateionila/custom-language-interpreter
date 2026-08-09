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
    custom_lang::Value result;
    std::string output;
};

custom_lang::Chunk compileSource(const std::string& source) {
    custom_lang::Lexer lexer(source);
    custom_lang::Parser parser(lexer.tokenize());
    custom_lang::Program program = parser.parse();
    custom_lang::Compiler compiler;
    return compiler.compile(program);
}

Execution executeSource(const std::string& source) {
    const custom_lang::Chunk chunk = compileSource(source);
    std::ostringstream output;
    custom_lang::VM vm;
    custom_lang::Value result = vm.execute(chunk, output);
    if (vm.stackSize() != 0) {
        throw std::runtime_error("Execution left values on the VM stack.");
    }
    return Execution{std::move(result), output.str()};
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

void testNamedAndAnonymousFunctions() {
    requireNumber(executeSource("fn value() { return 7; } value();").result, 7.0);
    requireNumber(executeSource("fn add(a, b) { return a + b; } add(2, 3);").result, 5.0);
    requireNumber(executeSource(
        "let multiply = fn(a, b) { return a * b; }; multiply(3, 4);").result,
        12.0);
}

void testReturnsAndArity() {
    require(custom_lang::isNone(executeSource("fn empty() {} empty();").result),
            "Implicit return must produce none.");
    require(custom_lang::isNone(executeSource("fn empty() { return; } empty();").result),
            "Empty return must produce none.");
    requireNumber(executeSource("fn value() { return 9; } value();").result, 9.0);
    requireRuntimeError("fn one(value) { return value; } one();", "Expected 1 arguments");
    requireRuntimeError("print();", "Expected 1 arguments");
}

void testRecursionRules() {
    requireNumber(executeSource(
        "fn factorial(value) { if (value <= 1) { return 1; } "
        "return value * factorial(value - 1); } factorial(6);").result,
        720.0);
    requireNumber(executeSource(
        "fn outer() { fn count(value) { if (value == 0) { return 0; } "
        "return 1 + count(value - 1); } return count(4); } outer();").result,
        4.0);
    requireCompileError(
        "fn first() { return second(); } fn second() { return first(); }",
        "Undefined binding 'second'");
}

void testClosureReadAndMutation() {
    requireNumber(executeSource(
        "fn makeReader() { let value = 8; return fn() { return value; }; } "
        "let reader = makeReader(); reader();").result,
        8.0);
    requireNumber(executeSource(
        "fn makeCounter(start) { var value = start; return fn(step) { "
        "value = value + step; return value; }; } "
        "let counter = makeCounter(10); counter(5); counter(2);").result,
        17.0);
    requireCompileError(
        "fn outer() { let value = 1; return fn() { value = 2; }; }",
        "immutable binding 'value'");
}

void testNestedAndSharedUpvalues() {
    requireNumber(executeSource(
        "fn outer() { let first = 1; fn middle() { let second = 2; "
        "return fn() { return first + second; }; } return middle(); } outer()();").result,
        3.0);
    requireNumber(executeSource(
        "var increment = fn() { return none; }; var read = fn() { return 0; }; "
        "fn setup() { var value = 0; increment = fn() { value = value + 1; }; "
        "read = fn() { return value; }; } setup(); increment(); increment(); read();").result,
        2.0);
}

void testImmutableCallableBindings() {
    requireCompileError("fn value() {} value = fn() {};", "immutable binding 'value'");
    requireCompileError(
        "fn outer() { fn value() {} value = fn() {}; }",
        "immutable binding 'value'");
    requireCompileError("fn value(parameter) { parameter = 2; }",
                        "immutable binding 'parameter'");
}

void testCallableIdentity() {
    const Execution execution = executeSource(
        "fn maker() { return fn() { return 1; }; } "
        "let first = maker(); let alias = first; let second = maker(); "
        "(first == alias) && !(first == second) && !(first == 1) && (print == print);"
    );
    require(std::holds_alternative<bool>(execution.result) &&
                std::get<bool>(execution.result),
            "Callable identity equality is incorrect.");
}

void testNativePrintAndDisplay() {
    const Execution execution = executeSource(
        "fn named() {} let anonymous = fn() {}; "
        "print(3); print(true); print(false); print(none); "
        "print(named); print(anonymous); print(print);"
    );
    require(execution.output ==
                "3\ntrue\nfalse\nnone\n<fn named>\n<fn>\n<native fn print>\n",
            "Native print display is incorrect: " + execution.output);
    require(custom_lang::isNone(execution.result), "Native print must return none.");
}

void testCallErrorsAndStackTrace() {
    requireRuntimeError("let value = 3; value();", "Only functions can be called");

    const std::string source =
        "fn inner() {\n"
        "    return 1 + true;\n"
        "}\n"
        "fn middle() { return inner(); }\n"
        "fn outer() { return middle(); }\n"
        "outer();\n";
    const custom_lang::Chunk chunk = compileSource(source);
    std::ostringstream output;
    custom_lang::VM vm;
    try {
        vm.execute(chunk, output);
        throw std::runtime_error("Expected nested runtime error.");
    } catch (const custom_lang::RuntimeError& error) {
        require(error.line() == 2, "Runtime error has the wrong source line.");
        const auto& trace = error.stackTrace();
        require(trace.size() == 4, "Runtime stack trace has the wrong depth.");
        require(trace[0].function == "inner" && trace[0].line == 2,
                "Missing inner stack frame.");
        require(trace[1].function == "middle" && trace[1].line == 4,
                "Missing middle stack frame.");
        require(trace[2].function == "outer" && trace[2].line == 5,
                "Missing outer stack frame.");
        require(trace[3].function == "<script>" && trace[3].line == 6,
                "Missing script stack frame.");
    }
}

void testRepeatedCalls() {
    requireNumber(executeSource(
        "fn makeCounter() { var value = 0; return fn() { value = value + 1; "
        "return value; }; } let first = makeCounter(); let second = makeCounter(); "
        "first(); first(); second(); first();").result,
        3.0);
}

}

int main() {
    const std::vector<std::pair<std::string, std::function<void()>>> tests{
        {"named and anonymous functions", testNamedAndAnonymousFunctions},
        {"returns and arity", testReturnsAndArity},
        {"recursion rules", testRecursionRules},
        {"closure read and mutation", testClosureReadAndMutation},
        {"nested and shared upvalues", testNestedAndSharedUpvalues},
        {"immutable callable bindings", testImmutableCallableBindings},
        {"callable identity", testCallableIdentity},
        {"native print and display", testNativePrintAndDisplay},
        {"call errors and stack trace", testCallErrorsAndStackTrace},
        {"repeated calls", testRepeatedCalls},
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
