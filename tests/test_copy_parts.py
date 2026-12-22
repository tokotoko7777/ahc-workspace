"""Compile the actual text a contestant copies, outside the checkout."""
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
LIB = ROOT / 'library'
EXAMPLES = {
    'lowlink.hpp': '1 1 2',
    'multi-source-bfs.hpp': '2 1 -1',
    'distinct-pair.hpp': '1',
    'edge-swap-delta.hpp': '1',
}


@unittest.skipUnless(shutil.which('g++'), 'requires GNU C++23')
class CopyPartsTests(unittest.TestCase):
    def run_cpp(self, source, expected=''):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'main.cpp'
            path.write_text(source, encoding='utf-8')
            subprocess.run(['g++', '-std=gnu++23', '-O2', '-Wall', '-Wextra', '-Werror',
                            'main.cpp', '-o', 'solver'], check=True, cwd=directory)
            output = subprocess.check_output([str(path.with_name('solver'))], cwd=directory,
                                             text=True, timeout=15)
            self.assertEqual(output.strip(), expected)

    def test_copy_one_with_its_readme_example(self):
        index = (LIB / 'README.md').read_text(encoding='utf-8')
        for name, expected in EXAMPLES.items():
            with self.subTest(name=name):
                header = (LIB / name).read_text(encoding='utf-8')
                self.assertIn('https://github.com/tokotoko7777/ahc-workspace/blob/docs/ahc-library-copy-parts/library/'
                              + name, header)
                self.assertNotRegex(header, r'(?m)^\s*#include\s*"')
                section, = [s for s in index.split('\n## ')
                            if f']({name})' in s and '```cpp' in s]
                example, = re.findall(r'```cpp\n(.*?)```', section, re.S)
                self.run_cpp(header + '\n' + example, expected)

    def test_include_copy_and_bundle(self):
        path = ROOT / 'tests' / 'copy_parts_test.cpp'
        copied = path.read_text(encoding='utf-8')
        for name in EXAMPLES:
            line = f'#include "../library/{name}"'
            self.assertEqual(copied.count(line), 1)
            copied = copied.replace(line, (LIB / name).read_text(encoding='utf-8'))
        self.assertNotIn('../library/', copied)
        self.run_cpp(copied)
        with tempfile.TemporaryDirectory() as directory:
            exe = Path(directory) / 'solver'
            subprocess.run(['g++', '-std=gnu++23', '-O2', str(path), '-o', str(exe)], check=True)
            subprocess.run([str(exe)], check=True, timeout=15)
        bundled = subprocess.check_output([sys.executable, str(ROOT / 'scripts/bundle.py'),
                                           str(path)], text=True)
        for name in EXAMPLES:
            self.assertIn('/blob/docs/ahc-library-copy-parts/library/' + name, bundled)
        self.run_cpp(bundled)

    def test_usage_from_root_main(self):
        text = (ROOT / 'USAGE.md').read_text(encoding='utf-8')
        example = re.search(r'```cpp\n(.*?)```', text, re.S).group(1)
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / 'main.cpp').write_text(example, encoding='utf-8')
            subprocess.run([sys.executable, str(ROOT / 'scripts/bundle.py'), 'main.cpp',
                            '-o', 'submit.cpp'], cwd=root, check=True)
            self.run_cpp((root / 'submit.cpp').read_text(encoding='utf-8'), '1')
