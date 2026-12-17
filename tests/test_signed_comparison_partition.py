"""Exhaustive small-partition checks and a minimal comparison oracle example."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


@unittest.skipUnless(shutil.which('g++'), 'g++ is required')
class SignedComparisonPartitionTests(unittest.TestCase):
    def test_default_and_ahc025_configuration(self):
        tests = (
            'tests/signed_comparison_partition_optimal_test.cpp',
            'tests/signed_comparison_partition_test.cpp',
            'examples/signed_comparison_partition.cpp',
        )
        configurations = ((), ('-DFJ_PLAN=2', '-DD2_BANK=14'))
        with tempfile.TemporaryDirectory() as folder:
            binary = Path(folder) / 'check'
            for flags in configurations:
                for source in tests:
                    with self.subTest(source=source, flags=flags):
                        subprocess.run(
                            ['g++', '-std=gnu++23', *flags, str(ROOT / source), '-o', str(binary)],
                            check=True, timeout=60,
                        )
                        subprocess.run([str(binary)], check=True, timeout=30)
