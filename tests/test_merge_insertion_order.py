"""Comparison-budgeted ordering: permutations, ties, and API example."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


@unittest.skipUnless(shutil.which('g++'), 'g++ is required')
class MergeInsertionOrderTests(unittest.TestCase):
    def test_order_and_budget(self):
        with tempfile.TemporaryDirectory() as folder:
            binary = Path(folder) / 'check'
            for source in ('tests/merge_insertion_order_test.cpp', 'examples/merge_insertion_order.cpp'):
                with self.subTest(source=source):
                    subprocess.run(
                        ['g++', '-std=c++20', str(ROOT / source), '-o', str(binary)],
                        check=True, timeout=60,
                    )
                    subprocess.run([str(binary)], check=True, timeout=30)
