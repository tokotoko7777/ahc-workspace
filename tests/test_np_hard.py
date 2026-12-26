"""Compile the ten stand-alone solvers and check the examples shown to users."""
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
FLAGS = ['g++', '-std=gnu++23', '-Wall', '-Wextra', '-Werror', '-pedantic']


@unittest.skipUnless(shutil.which('g++'), 'requires GNU C++23')
class NpHardTests(unittest.TestCase):
    def test_small_instances_and_witnesses(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / 'solver'
            for group in ('steiner', 'graph', 'allocation', 'dp'):
                with self.subTest(group=group):
                    src = ROOT / 'tests' / f'np_{group}_test.cpp'
                    subprocess.run([*FLAGS, '-O2', src, '-o', exe], check=True)
                    subprocess.run([exe], check=True, timeout=30)

    def test_pasted_examples(self):
        # 各例で #include の 1 行をヘッダ本文に置換。リポジトリの外で 1 ファイルにして試す。
        guide = (ROOT / 'docs/NP_HARD.md').read_text(encoding='utf-8')
        examples = re.findall(r'```cpp\n(.*?)```', guide, re.S)
        names = set()
        with tempfile.TemporaryDirectory() as folder:
            src = Path(folder) / 'main.cpp'
            exe = Path(folder) / 'solver'
            for example in examples:
                name, = re.findall(r'#include "(library/[\w-]+\.hpp)"', example)
                names.add(name)
                with self.subTest(header=name):
                    expected, = re.findall(r'// 出力 (\d+)', example)
                    header = (ROOT / name).read_text(encoding='utf-8')
                    src.write_text(example.replace(f'#include "{name}"', header), encoding='utf-8')
                    subprocess.run([*FLAGS, src, '-o', exe], cwd=folder, check=True)
                    result = subprocess.run([exe], cwd=folder, check=True, timeout=10,
                                            text=True, capture_output=True)
                    self.assertEqual(result.stdout.strip(), expected)
        self.assertEqual(len(names), 10)
