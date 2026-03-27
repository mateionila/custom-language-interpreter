from __future__ import annotations

from io import StringIO
import unittest

from interpreter import run_source


class InterpreterTests(unittest.TestCase):
    def execute(self, source: str) -> tuple[object, str]:
        output = StringIO()
        result = run_source(source, output=output)
        return result, output.getvalue()

    def test_arithmetic_and_print(self) -> None:
        result, output = self.execute("print 2 + 3 * 4;")
        self.assertIsNone(result)
        self.assertEqual(output.strip(), "14")

    def test_while_loop_updates_variable(self) -> None:
        source = """
        var x = 1;
        while (x < 4) {
            print x;
            x = x + 1;
        }
        """

        result, output = self.execute(source)
        self.assertIsNone(result)
        self.assertEqual(output.strip().splitlines(), ["1", "2", "3"])

    def test_functions_create_closures(self) -> None:
        source = """
        fun makeCounter(start) {
            fun next(step) {
                start = start + step;
                return start;
            }
            return next;
        }

        var counter = makeCounter(10);
        print counter(5);
        print counter(2);
        """

        result, output = self.execute(source)
        self.assertIsNone(result)
        self.assertEqual(output.strip().splitlines(), ["15", "17"])

    def test_expression_statement_returns_last_value(self) -> None:
        result, output = self.execute("1 + 2;")
        self.assertEqual(result, 3)
        self.assertEqual(output, "")


if __name__ == "__main__":
    unittest.main()
