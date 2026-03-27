# Custom Language Interpreter

A small interpreter for a custom programming language implemented in Python. It covers the full pipeline from lexical analysis and parsing to AST evaluation and runtime scope management.

## Tech Stack

- Python
- Object-Oriented Programming
- Recursive-Descent Parsing
- Abstract Syntax Tree (AST)
- Visitor Pattern
- Lexical Scoping and Closures

## What This Project Does

The interpreter reads source code from a `citire.txt` file and executes a custom language with support for:

- integer literals and arithmetic expressions
- comparison and logical operators
- variable declarations and assignments
- block scopes
- `if / else` conditionals
- `while` loops
- user-defined functions
- function calls with argument validation
- `return` statements
- `print` statements
- boolean and `nil` literals

## Core Concepts Implemented

This project includes:

- tokenization through a handwritten lexer
- syntax analysis with a recursive-descent parser
- AST construction for language statements and expressions
- tree-walk interpretation using the Visitor pattern
- lexical environments implemented with chained scopes
- closures by preserving the environment where a function is declared
- runtime error handling for invalid assignments, missing variables, and invalid function calls

## Architecture

The codebase is modularized into focused components:

- [`interpreter/lexer.py`](/Users/onila-matei/Desktop/interpretor_py/interpreter/lexer.py): converts raw source code into tokens
- [`interpreter/parser.py`](/Users/onila-matei/Desktop/interpretor_py/interpreter/parser.py): builds AST nodes based on the grammar and operator precedence
- [`interpreter/ast_nodes.py`](/Users/onila-matei/Desktop/interpretor_py/interpreter/ast_nodes.py): models expressions, statements, functions, and control flow
- [`interpreter/runtime.py`](/Users/onila-matei/Desktop/interpretor_py/interpreter/runtime.py): executes AST nodes, handles scope management, and evaluates functions
- [`interpreter/tokens.py`](/Users/onila-matei/Desktop/interpretor_py/interpreter/tokens.py): centralizes token types and keyword mapping
- [`interpreter/errors.py`](/Users/onila-matei/Desktop/interpretor_py/interpreter/errors.py): defines domain-specific lexer, parser, and runtime errors
- [`interpreter/runner.py`](/Users/onila-matei/Desktop/interpretor_py/interpreter/runner.py): provides the execution pipeline and CLI entrypoint
- [`spi.py`](/Users/onila-matei/Desktop/interpretor_py/spi.py): lightweight compatibility entrypoint for running the project from the root

## Example Program

```txt
var x = 3;
var y = 4;

fun add(a, b) {
  return a + b;
}

if (x < y) {
  print add(x, y);
}

while (x < 6) {
  print x;
  x = x + 1;
}
```

## How To Run

1. Create a file named `citire.txt` in the project root.
2. Paste your program into that file.
3. Run:

```bash
python3 spi.py
```

Or use the package entrypoint:

```bash
python3 -m interpreter
```

No external dependencies are required beyond Python 3.

## Testing

Run the unit tests with:

```bash
python3 -m unittest discover -s tests -p "test_*.py"
```

## Current Limitations

The language is intentionally small and focused on core interpreter mechanics. It currently works with integer values and a file-based input flow.

## Future Improvements

Possible next steps:

- support for strings and floating-point numbers
- a REPL for interactive execution
- better syntax and runtime error reporting
- comments in source code
- more unit tests for lexer, parser, and interpreter behavior
- a clearer formal grammar specification

## Repository Structure

```txt
.
├── README.md
├── interpreter
│   ├── __init__.py
│   ├── __main__.py
│   ├── ast_nodes.py
│   ├── errors.py
│   ├── lexer.py
│   ├── parser.py
│   ├── runner.py
│   ├── runtime.py
│   └── tokens.py
├── spi.py
└── tests
    └── test_interpreter.py
```
