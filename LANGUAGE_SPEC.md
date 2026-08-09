# Language Specification v0.1

This document defines version 0.1 of the implemented C++ language. The existing Python interpreter remains a historical reference implementation and keeps its current syntax and behavior.

## Lexical syntax

Source text is UTF-8. Identifiers use ASCII letters, digits, and `_`, and may not begin with a digit. Keywords are case-sensitive.

Keywords:

```text
let var fn if else while return true false none
```

`print` is a predeclared function, not a keyword. The old words `fun`, `nil`, `and`, and `or` are ordinary identifiers and receive no compatibility behavior.

Operators and punctuation:

```text
( ) { } , ;
+ - * /
! != = ==
< <= > >=
&& ||
```

Numbers use decimal double-precision syntax:

```text
0
42
3.14
```

Scientific notation is not part of version 0.1. A `//` sequence starts a line comment. Whitespace otherwise separates tokens and has no meaning. Strings are not supported because the current VM has no string representation.

## Grammar

```text
program           -> declaration* EOF ;

declaration       -> letDecl
                   | varDecl
                   | functionDecl
                   | statement ;

letDecl           -> "let" IDENTIFIER "=" expression ";" ;
varDecl           -> "var" IDENTIFIER "=" expression ";" ;
functionDecl      -> "fn" IDENTIFIER "(" parameters? ")" block ;

statement         -> ifStmt
                   | whileStmt
                   | returnStmt
                   | block
                   | expressionStmt ;

ifStmt            -> "if" "(" expression ")" statement
                     ("else" statement)? ;
whileStmt         -> "while" "(" expression ")" statement ;
returnStmt        -> "return" expression? ";" ;
block             -> "{" declaration* "}" ;
expressionStmt    -> expression ";" ;

expression        -> assignment ;
assignment        -> IDENTIFIER "=" assignment
                   | logicOr ;
logicOr           -> logicAnd ("||" logicAnd)* ;
logicAnd          -> equality ("&&" equality)* ;
equality          -> comparison (("==" | "!=") comparison)* ;
comparison        -> term ((">" | ">=" | "<" | "<=") term)* ;
term              -> factor (("+" | "-") factor)* ;
factor            -> unary (("*" | "/") unary)* ;
unary             -> ("!" | "-") unary
                   | call ;
call              -> primary ("(" arguments? ")")* ;
primary           -> NUMBER
                   | "true"
                   | "false"
                   | "none"
                   | IDENTIFIER
                   | anonymousFunction
                   | "(" expression ")" ;

anonymousFunction -> "fn" "(" parameters? ")" block ;
parameters        -> IDENTIFIER ("," IDENTIFIER)* ;
arguments         -> expression ("," expression)* ;
```

Semicolons are required. Unary `+`, the old `print expression;` statement, and old keyword aliases are not accepted.

## Runtime values

Version 0.1 has these runtime types:

- `number`, represented by a double-precision value;
- `bool`;
- `none`;
- function;
- closure;
- the native `print` function.

There are no strings, arrays, objects, classes, modules, exceptions, or user-defined types.

`none` represents the absence of a value. A function without an explicit value return produces `none`.

## Bindings and scope

`let` declares an immutable binding. `var` declares a mutable binding. Both forms require an initializer.

```text
let answer = 42;
var count = 0;
```

Assignment to a `let`, function declaration, parameter, or built-in binding is a compile error. Assignment to a `var` is allowed. The mutability rule remains attached to a captured binding, so a closure may mutate a captured `var` but not a captured `let`.

Scopes are lexical. A name must be declared before use. A duplicate declaration in the same scope, including global scope, is a compile error. A nested scope may shadow an outer binding. Assignment never creates a global implicitly.

A binding enters its scope after its initializer has been compiled. A shadowing initializer may therefore read an outer binding with the same name. Without an outer declaration, reading the new name in its own initializer is a compile error.

Parameters are immutable local bindings. A named function binding becomes visible before its body is compiled, which permits direct recursion. Under declaration-before-use rules, mutually recursive functions require the referenced function to have been declared already and are therefore not supported by two ordinary sequential declarations.

The native `print` binding exists in global scope before user code is compiled and cannot be redeclared.

## Functions and closures

Named and anonymous functions are first-class values.

```text
fn add(a, b) {
    return a + b;
}

let multiply = fn(a, b) {
    return a * b;
};
```

Arguments are evaluated from left to right. Calls require exactly the declared number of arguments. Calling a non-callable value is a runtime error.

Functions capture lexical bindings. Captured mutable variables are shared between closures that close over the same declaration. A captured value remains alive after its declaring function returns.

`return` is valid only in a function. `return expression;` returns the expression value. `return;` and reaching the end of a function return `none`. A top-level `return` is a compile error.

## Conditions and logical operators

Conditions are strict. The condition of `if` or `while` must evaluate to `bool`; every other type produces a runtime error.

`!` accepts one boolean and returns its negation. `&&` and `||` require boolean operands and short-circuit from left to right. A non-boolean left operand is an error before a short-circuit decision. A right operand is checked only when it is evaluated.

Logical operators return `bool`, not one of their original operands.

## Arithmetic and comparison

`+`, `-`, `*`, and `/` require two numbers and return a number. Unary `-` requires a number. `<`, `<=`, `>`, and `>=` require two numbers and return a boolean. There is no implicit coercion.

Division by positive zero or negative zero produces a runtime error. It never returns infinity or NaN.

## Equality

`none == none` is true. Values of different runtime types are unequal. Numbers and booleans compare by value. Functions, closures, and native functions compare by runtime identity. A callable reference compares equal to itself. Two closures created separately from the same function compare unequal. A callable compared with another runtime type is unequal. Bytecode is never compared structurally.

`!=` is the boolean negation of `==`. Equality performs no coercion.

## Printing and program results

`print` is a native function with arity one:

```text
print(value);
```

It writes the normal display form followed by a newline and returns `none`. Numbers use a compact decimal representation. Booleans display as `true` and `false`; absence displays as `none`. Named functions display as `<fn name>`, anonymous functions as `<fn>`, and the native function as `<native fn print>`. Callable display never contains a memory address.

The file CLI does not print the value of a bare expression statement. User-visible output is produced only through `print(...)`. Compared with the preserved baseline, file execution no longer prints the final non-`none` expression result. A future REPL may display the result of its final expression, but file execution does not.

## Errors

Errors are separated into four categories:

- lexical errors for invalid source characters or malformed tokens;
- parse errors for invalid grammar;
- compile errors for invalid declarations, name resolution, mutability, or return placement;
- runtime errors for invalid dynamic operand types, calls, conditions, arity, and division by zero.

Compile errors include a source line and column or the most precise location retained by the AST. Runtime errors include a message, source line, and function call stack. The VM resets transient stack state after a runtime error.

## Supported and unsupported features

Version 0.1 supports declarations, assignment, lexical blocks, conditionals, loops, named and anonymous functions, recursion, closures, strict operators, and native printing.

It does not support strings, arrays, maps, objects, classes, methods, modules, imports, exceptions, `for`, `break`, `continue`, pattern matching, async functions, generators, static typing, bytecode serialization, native-code compilation, or a JIT.

## Historical Phase 0 baseline audit

Commit `610a2c1` preserves the expression-only Milestone 1 VM. It has a lexer, expression AST, parser, bytecode chunk, compiler, stack VM, source lines, disassembly, and a file CLI. At that checkpoint it did not yet have declarations, name resolution, globals, local slots, jumps, loops, functions, calls, call frames, closures, or upvalues.

Behavior at that checkpoint:

- keywords are `and`, `else`, `false`, `fun`, `if`, `nil`, `or`, `print`, `return`, `true`, `var`, and `while`, although most are not parsed yet;
- parsed statements are only special-form `print` and expression statements;
- runtime values are `nil`, boolean, and double;
- arithmetic and numeric comparison are strict;
- equality is type-sensitive;
- `!` uses falsey/truthy rules where only `nil` and `false` are falsey;
- the VM has a special print opcode;
- the compiler preserves the last expression result and the CLI prints it;
- there are no bindings, scopes, globals, functions, closures, or return statements despite tokens reserved for some of them.

## Historical migration audit

Semantic changes identified at the checkpoint:

- `Fun`, `Nil`, `And`, `Or`, and `Print` token behavior;
- `PrintStatement` parsing and AST handling;
- `OpCode::Nil`, `OpCode::Print`, `isNil`, `isTruthy`, and `nil` display behavior;
- unary `+` support and truthiness-based `!`;
- tests and the CLI smoke program that exercise old syntax.

User-facing names identified at the checkpoint:

- the `lox` executable name and usage text;
- CMake targets and `LOXVM_ENABLE_SANITIZERS`;
- the `.lox` smoke-test extension;
- the public `lox` C++ namespace, because it exposed terminology that no longer described the language.

Documentation occurrences identified at the checkpoint:

- README examples and feature descriptions currently document the Python interpreter and should not be blindly replaced;
- the README needs a separate C++ language section in the final documentation phase;
- current absolute README links are independently broken but are unrelated to early migration behavior.

Harmless generic internal names that should remain:

- `Compiler`, `Parser`, `Chunk`, `VM`, `Value`, `Function`, `Closure`, and ordinary opcode terminology.

Occurrences intentionally kept during migration:

- all Python source and Python tests;
- historical Python syntax where it is clearly labeled as belonging to the Python interpreter;
- the preserved VM baseline in Git history.

## Migration table

| Current behavior | New behavior | Files affected | VM change required |
| --- | --- | --- | --- |
| `nil` literal | `none` literal | token, lexer, parser, value, compiler, tests | Rename the absence opcode or retain it as an internal encoding; change display |
| `fun`, `and`, `or` reserved | `fn`, `&&`, `||` | token, lexer, parser, tests | Add short-circuit jumps in the later control-flow work |
| Unary `+` | Not supported | parser, compiler, tests | Remove `Positive` emission and execution |
| `print expression;` statement | Native `print(value)` call | AST, parser, compiler, VM, value, tests | Remove active print opcode use; add native callable and call support |
| Final expression printed by CLI | Expression statements produce no implicit output | compiler, main, tests | Do not print the compiler result during file execution; discard intermediate expression results |
| Lox-style truthiness | Strict boolean conditions and logic | value, compiler, VM, tests | Add runtime boolean guards and conditional jumps |
| No declarations in C++ | Initialized `let` and `var` | token, AST, parser, compiler, chunk, VM, tests | Add globals, local slots, mutability metadata, reads, and writes |
| No scopes in C++ | Lexical scope and nested shadowing | AST, parser, compiler, VM, tests | Add scope depth and local lifetime handling |
| No control flow in C++ | `if/else` and `while` | AST, parser, compiler, chunk, VM, tests | Add forward jumps and loop back-edges |
| No functions in C++ | Named and anonymous `fn` | value, AST, parser, compiler, chunk, VM, tests | Add function objects, calls, frames, arity, and return |
| No closures in C++ | Lexical closures and mutable captured `var` | value, compiler, chunk, VM, tests | Add closure objects and open/closed upvalues |
| No compile-time symbols | Declaration-before-use and duplicate checks | compiler, tests | Extend compiler local/global metadata |
| Host double division by zero | Runtime error for `+0.0` and `-0.0` | VM, tests | Add an explicit zero-divisor check |
| No runtime call stack | Source-located function stack traces | compiler, chunk, VM, tests | Record function names and frame instruction positions |
| Lox-facing executable and namespace | Neutral terminology | CMake, headers, sources, tests | No bytecode behavior change |

## Approved migration decisions

The Milestone 1 architecture was extended directly. Its bytecode chunk, stack VM, compiler pipeline, and disassembler remain the foundation.

Phase 2 added globals, locals, control flow, strict runtime checks, mutability, and metadata needed by later captures. Phase 3 added captured-binding behavior with functions, call frames, closures, and upvalues.

Parameters are immutable. Assignment to a parameter is a compile error. Duplicate global declarations are compile errors under the same rule as duplicate declarations in one local scope.

Former keywords `fun`, `nil`, `and`, and `or` are ordinary identifiers. This permits declarations such as `let nil = 3;` but provides no old-syntax compatibility. `fun test() {}`, `print 10;`, and `true and false` are not valid versions of their former constructs.

Named functions are declared as immutable before their bodies are compiled, which permits direct recursion. A function cannot call another function declared later, so forward mutual recursion is not supported.

Explicit old-facing C++ names now use the temporary neutral forms `custom_lang` and `custom_lang_vm`. Generic working names remain unchanged, and source examples use `.lang`. A permanent language name has not been selected, and the repository has not been renamed.
