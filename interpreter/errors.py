class InterpreterError(Exception):
    pass


class LexerError(InterpreterError):
    pass


class ParserError(InterpreterError):
    pass


class RuntimeError(InterpreterError):
    pass


class ReturnSignal(Exception):
    def __init__(self, value):
        self.value = value
