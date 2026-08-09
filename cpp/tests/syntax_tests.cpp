#include "ast.hpp"
#include "lexer.hpp"
#include "parser.hpp"
#include "token.hpp"

#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

custom_lang::Program parseSource(const std::string& source) {
    custom_lang::Lexer lexer(source);
    custom_lang::Parser parser(lexer.tokenize());
    return parser.parse();
}

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void requireParseError(const std::string& source) {
    try {
        parseSource(source);
        throw std::runtime_error("Expected a parse error.");
    } catch (const custom_lang::ParseError&) {
    }
}

void testNewTokens() {
    custom_lang::Lexer lexer("let var fn none && || !");
    const auto tokens = lexer.tokenize();
    const std::vector<custom_lang::TokenType> expected{
        custom_lang::TokenType::Let,  custom_lang::TokenType::Var,   custom_lang::TokenType::Fn,
        custom_lang::TokenType::None, custom_lang::TokenType::AndAnd, custom_lang::TokenType::OrOr,
        custom_lang::TokenType::Bang, custom_lang::TokenType::EndOfFile,
    };
    require(tokens.size() == expected.size(), "Unexpected token count.");
    for (std::size_t index = 0; index < expected.size(); ++index) {
        require(tokens[index].type == expected[index], "Unexpected new token type.");
    }
}

void testFormerKeywordsAreIdentifiers() {
    custom_lang::Lexer lexer("fun nil and or print");
    const auto tokens = lexer.tokenize();
    for (std::size_t index = 0; index < 5; ++index) {
        require(tokens[index].type == custom_lang::TokenType::Identifier,
                "Former keyword remains reserved.");
    }

    const auto program = parseSource("let nil = 3;");
    const auto* declaration = dynamic_cast<const custom_lang::VariableDeclaration*>(program[0].get());
    require(declaration != nullptr, "Expected a binding declaration.");
    require(declaration->name.lexeme == "nil", "Expected nil to be a legal name.");
    require(!declaration->isMutable, "Expected let to be immutable metadata.");
}

void testDeclarationsAndControlFlowParse() {
    const auto program = parseSource(
        "let fixed = 1; var moving = 2; if (true) { moving = 3; } "
        "else while (false) moving = 4;");
    require(program.size() == 3, "Unexpected declaration count.");
    const auto* fixed = dynamic_cast<const custom_lang::VariableDeclaration*>(program[0].get());
    const auto* moving = dynamic_cast<const custom_lang::VariableDeclaration*>(program[1].get());
    require(fixed != nullptr && !fixed->isMutable, "Expected immutable let metadata.");
    require(moving != nullptr && moving->isMutable, "Expected mutable var metadata.");
    require(dynamic_cast<const custom_lang::IfStatement*>(program[2].get()) != nullptr,
            "Expected if statement.");
}

void testSymbolicLogicalOperatorsParse() {
    const auto program = parseSource("true || false && true;");
    const auto* statement = dynamic_cast<const custom_lang::ExpressionStatement*>(program[0].get());
    const auto* outer = dynamic_cast<const custom_lang::LogicalExpression*>(statement->expression.get());
    require(outer != nullptr && outer->operatorToken.type == custom_lang::TokenType::OrOr,
            "Expected logical-or expression.");
    const auto* inner = dynamic_cast<const custom_lang::LogicalExpression*>(outer->right.get());
    require(inner != nullptr && inner->operatorToken.type == custom_lang::TokenType::AndAnd,
            "Expected logical-and precedence.");
}

void testPrintParsesAsCall() {
    const auto program = parseSource("print(10);");
    const auto* statement = dynamic_cast<const custom_lang::ExpressionStatement*>(program[0].get());
    const auto* call = dynamic_cast<const custom_lang::CallExpression*>(statement->expression.get());
    require(call != nullptr && call->arguments.size() == 1, "Expected one-argument call.");
    const auto* callee = dynamic_cast<const custom_lang::VariableExpression*>(call->callee.get());
    require(callee != nullptr && callee->name.lexeme == "print",
            "Expected print to be an identifier callee.");
}

void testFunctionsParse() {
    const auto namedProgram = parseSource("fn add(a, b) { return a + b; }");
    const auto* named = dynamic_cast<const custom_lang::FunctionDeclaration*>(namedProgram[0].get());
    require(named != nullptr && named->name.lexeme == "add", "Expected named function.");
    require(named->parameters.size() == 2, "Expected two named-function parameters.");

    const auto anonymousProgram = parseSource("let multiply = fn(a, b) { return a * b; };");
    const auto* declaration =
        dynamic_cast<const custom_lang::VariableDeclaration*>(anonymousProgram[0].get());
    const auto* function =
        dynamic_cast<const custom_lang::FunctionExpression*>(declaration->initializer.get());
    require(function != nullptr && function->parameters.size() == 2,
            "Expected anonymous function expression.");
}

void testOldSyntaxIsRejected() {
    requireParseError("fun test() {}");
    requireParseError("print 10;");
    requireParseError("true and false;");
    requireParseError("+1;");
}

void testMalformedSyntaxReportsLocation() {
    try {
        parseSource("\nlet value = ;");
        throw std::runtime_error("Expected malformed declaration error.");
    } catch (const custom_lang::ParseError& error) {
        require(error.line() == 2, "Parse error has the wrong source line.");
        require(error.column() == 13, "Parse error has the wrong source column.");
    }
    requireParseError("let missing;");

    for (const std::string source : {"&", "|"}) {
        try {
            custom_lang::Lexer lexer(source);
            lexer.tokenize();
            throw std::runtime_error("Expected malformed logical operator error.");
        } catch (const custom_lang::LexerError& error) {
            require(error.line() == 1 && error.column() == 1,
                    "Lexer error has the wrong source location.");
        }
    }

    try {
        custom_lang::Lexer lexer("\"text\"");
        lexer.tokenize();
        throw std::runtime_error("Expected unsupported string error.");
    } catch (const custom_lang::LexerError& error) {
        require(error.line() == 1 && error.column() == 1,
                "String error has the wrong source location.");
    }
}

}

int main() {
    const std::vector<std::pair<std::string, std::function<void()>>> tests{
        {"new tokens", testNewTokens},
        {"former keywords are identifiers", testFormerKeywordsAreIdentifiers},
        {"declarations and control flow parse", testDeclarationsAndControlFlowParse},
        {"symbolic logical operators parse", testSymbolicLogicalOperatorsParse},
        {"print parses as call", testPrintParsesAsCall},
        {"functions parse", testFunctionsParse},
        {"old syntax is rejected", testOldSyntaxIsRejected},
        {"malformed syntax reports location", testMalformedSyntaxReportsLocation},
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
