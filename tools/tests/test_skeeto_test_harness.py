"""Quick regressions for production extraction and fixture writing."""
import _fixture_paths
from pathlib import Path
import tempfile
import unittest

from test_support.msvc import _newest_complete
from test_support.harness import block, require_block, write_cpp


class TestHarness(unittest.TestCase):
    def test_ignore_nonstructural_braces(self):
        expected = r'''static int F() { // }
  const char* raw=R"cpp( } { )cpp"; /* } */
  return '}' + (1'000 > 0 ? 1 : 0);
}'''
        self.assertEqual(block("int other;\n" + expected + "\nvoid G() {}", r"^static int F\("),
                         expected)

    def test_missing_or_unbalanced_is_a_failure(self):
        with self.assertRaisesRegex(ValueError, "missing production block"):
            block("int other;", r"^int F")
        with self.assertRaisesRegex(ValueError, "unbalanced production block"):
            block("int F() { if (1) { }", r"^int F")

    def test_declaration_cannot_steal_the_next_definition(self):
        with self.assertRaisesRegex(ValueError, "declaration has no production body"):
            block("void Removed();\nvoid Other() {}", r"^void Removed\(")
        statement = "for (int i=0; i<3; ++i) { handle(i); }"
        self.assertEqual(block(statement, r"^for "), statement)

    def test_discovery_ignores_partial_or_nonversioned_directories(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            for name in ("10.0.9", "10.0.10", "10.0.99", "preview"):
                entry = root / name
                entry.mkdir()
                if name != "10.0.99":
                    (entry / "header.h").touch()
            self.assertEqual(_newest_complete(root, ("header.h",)), root / "10.0.10")
            self.assertIsNone(_newest_complete(root, ("missing.lib",)))

    def test_fixture_crlf_is_idempotent_and_errors_name_source(self):
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "fixture.cpp"
            write_cpp(path, "a\r\nb\nc\r")
            self.assertEqual(path.read_bytes(), b"a\r\nb\r\nc\r\n")
            write_cpp(path, path.read_bytes().decode())
            self.assertEqual(path.read_bytes(), b"a\r\nb\r\nc\r\n")
            with self.assertRaisesRegex(ValueError, "fixture.cpp: missing"):
                require_block(path, r"^int F")


if __name__ == "__main__":
    unittest.main()
