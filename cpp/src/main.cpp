#include "chunk.hpp"
#include "compiler.hpp"
#include "lexer.hpp"
#include "parser.hpp"
#include "value.hpp"
#include "vm.hpp"

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace {

std::string readSource(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::ios_base::failure("Source file not found: " + path);
    }
    std::ostringstream source;
    source << file.rdbuf();
    return source.str();
}

}

int main(int argc, char* argv[]) {
    bool disassemble = false;
    std::string path;
    if (argc == 2) {
        path = argv[1];
    } else if (argc == 3 && std::string(argv[1]) == "--disassemble") {
        disassemble = true;
        path = argv[2];
    } else {
        std::cerr << "Usage: lox [--disassemble] <source-file>\n";
        return 64;
    }

    try {
        lox::Lexer lexer(readSource(path));
        lox::Parser parser(lexer.tokenize());
        lox::Program program = parser.parse();
        lox::Compiler compiler;
        const lox::Chunk chunk = compiler.compile(program);
        if (disassemble) {
            lox::disassembleChunk(chunk, path, std::cout);
        }
        lox::VM vm;
        const lox::Value result = vm.execute(chunk, std::cout);
        if (!lox::isNil(result)) {
            std::cout << lox::valueToString(result) << '\n';
        }
        return 0;
    } catch (const std::ios_base::failure& error) {
        std::cerr << error.what() << '\n';
        return 66;
    } catch (const lox::LexerError& error) {
        std::cerr << "Compile error [line " << error.line() << ", column " << error.column()
                  << "]: " << error.what() << '\n';
        return 65;
    } catch (const lox::ParseError& error) {
        std::cerr << "Compile error [line " << error.line() << ", column " << error.column()
                  << "]: " << error.what() << '\n';
        return 65;
    } catch (const lox::CompileError& error) {
        std::cerr << "Compile error [line " << error.line() << "]: " << error.what() << '\n';
        return 65;
    } catch (const lox::RuntimeError& error) {
        std::cerr << "Runtime error [line " << error.line() << "]: " << error.what() << '\n';
        return 70;
    }
}
