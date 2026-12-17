"""One C++17 library check under the existing Python unittest entry point."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]

@unittest.skipUnless(shutil.which("g++"), "g++ is required")
class MaskedBfsTests(unittest.TestCase):
    def test_repeated_masks_with_naive_reference(self):
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / "check"
            build = subprocess.run(
                ["g++", "-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror", "-pedantic",
                 "-I", str(ROOT), str(ROOT / "tests/masked_bfs_workspace_test.cpp"), "-o", str(exe)],
                capture_output=True, text=True,
            )
            self.assertEqual(build.returncode, 0, build.stderr)
            result = subprocess.run([exe], capture_output=True, text=True, timeout=20)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn("rollover=ok", result.stdout)
