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
        std::cerr << "Usage: custom_lang [--disassemble] <source-file>\n";
        return 64;
    }

    try {
        custom_lang::Lexer lexer(readSource(path));
        custom_lang::Parser parser(lexer.tokenize());
        custom_lang::Program program = parser.parse();
        custom_lang::Compiler compiler;
        const custom_lang::Chunk chunk = compiler.compile(program);
        if (disassemble) {
            custom_lang::disassembleChunk(chunk, path, std::cout);
        }
        custom_lang::VM vm;
        vm.execute(chunk, std::cout);
        return 0;
    } catch (const std::ios_base::failure& error) {
        std::cerr << error.what() << '\n';
        return 66;
    } catch (const custom_lang::LexerError& error) {
        std::cerr << "Compile error [line " << error.line() << ", column " << error.column()
                  << "]: " << error.what() << '\n';
        return 65;
    } catch (const custom_lang::ParseError& error) {
        std::cerr << "Compile error [line " << error.line() << ", column " << error.column()
                  << "]: " << error.what() << '\n';
        return 65;
    } catch (const custom_lang::CompileError& error) {
        std::cerr << "Compile error [line " << error.line() << "]: " << error.what() << '\n';
        return 65;
    } catch (const custom_lang::RuntimeError& error) {
        std::cerr << "Runtime error [line " << error.line() << "]: " << error.what() << '\n';
        for (const auto& frame : error.stackTrace()) {
            std::cerr << "  at " << frame.function << " [line " << frame.line << "]\n";
        }
        return 70;
    }
}
