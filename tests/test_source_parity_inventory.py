#!/usr/bin/env python3
"""Regression tests for the source inventory's counting and group semantics."""
import tempfile
import unittest
from pathlib import Path

from source_parity_inventory import (measure, measure_group, group_cell, deviation,
                                     byte_relation, exact_native_comparison)


class InventoryTests(unittest.TestCase):
    def test_group_deduplicates_and_reports_missing(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "first.c").write_bytes(b"one\ntwo\n")
            (root / "second.c").write_bytes(b"three")
            present, missing = measure_group(
                root, ("first.c", "first.c", "second.c", "missing.c"))
            self.assertEqual(len(present), 2)
            self.assertEqual(sum(row[1] for row in present), 3)
            self.assertEqual(sum(row[2] for row in present), 13)
            self.assertEqual(missing, ["missing.c"])
            formatted = group_cell((present, missing), 6)
            self.assertIn("50.0%", formatted)
            self.assertIn("missing.c", formatted)

    def test_exact_content_not_just_length(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            c, cpp = root / "c", root / "cpp"
            c.mkdir()
            cpp.mkdir()
            (c / "same.c").write_bytes(b"abc\n")
            (cpp / "same.cpp").write_bytes(b"abc\n")
            (c / "size.c").write_bytes(b"abc\n")
            (cpp / "size.cpp").write_bytes(b"xyz\n")
            (c / "different.h").write_bytes(b"longer\n")
            (cpp / "different.h").write_bytes(b"x\n")
            (c / "missing.h").write_bytes(b"missing\n")
            paths = ("same.c", "size.c", "different.h", "missing.h")
            self.assertEqual(dict(exact_native_comparison(c, cpp, paths)), {
                "same.c": "IDENTICAL", "size.c": "SAME_SIZE",
                "different.h": "DIFFERENT_SIZE", "missing.h": "MISSING",
            })
            self.assertEqual(byte_relation(c, None, cpp, None), "MISSING")

    def test_fallback_is_not_an_aggregate(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "a").write_bytes(b"a\n")
            (root / "b").write_bytes(b"b\nc\n")
            self.assertEqual(measure(root, ("missing", "a", "b")), ("a", 1, 2))
            self.assertEqual(deviation(("a", 100, 100), ("b", 50, 50), 15),
                             "OUTSIDE (-50)")


if __name__ == "__main__":
    unittest.main()
