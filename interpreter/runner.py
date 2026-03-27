from __future__ import annotations

from pathlib import Path
from typing import TextIO
import sys

from .errors import InterpreterError
from .lexer import Lexer
from .parser import Parser
from .runtime import Environment, Interpreter


DEFAULT_SOURCE_FILE = "citire.txt"


def run_source(source: str, output: TextIO | None = None) -> object:
    lexer = Lexer(source)
    tokens = lexer.tokenize()
    parser = Parser(tokens)
    statements = parser.parse()
    interpreter = Interpreter(environment=Environment(), output=output)
    return interpreter.execute(statements)


def run_file(path: str | Path = DEFAULT_SOURCE_FILE, output: TextIO | None = None) -> object:
    source_path = Path(path)
    source = source_path.read_text(encoding="utf-8")
    return run_source(source, output=output)


def main(argv: list[str] | None = None) -> int:
    argv = argv if argv is not None else sys.argv[1:]
    source_path = Path(argv[0]) if argv else Path(DEFAULT_SOURCE_FILE)

    try:
        result = run_file(source_path)
    except FileNotFoundError:
        print(f"Source file not found: {source_path}", file=sys.stderr)
        return 66
    except InterpreterError as error:
        print(f"Interpreter error: {error}", file=sys.stderr)
        return 65

    if result is not None:
        print(result)
    return 0
