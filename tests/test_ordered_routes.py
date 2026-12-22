"""Build and run the exact two raw-header examples from ORDERED_ROUTES.md."""
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
FLAGS = ['g++', '-std=gnu++23', '-O2', '-Wall', '-Wextra', '-Werror']


@unittest.skipUnless(shutil.which('g++'), 'GNU C++23 required')
class OrderedRoutes(unittest.TestCase):
    def test_against_enumeration(self):
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / 'check'
            subprocess.run(FLAGS + [ROOT / 'tests/ordered_routes_test.cpp', '-o', exe], check=True)
            subprocess.run([exe], check=True, timeout=30)

    def test_pasted_main(self):
        doc = (ROOT / 'docs/ORDERED_ROUTES.md').read_text(encoding='utf-8')
        window, merge = re.findall(r'```cpp\n(.*?)```', doc, re.S)
        for name, body, want in [('route-window-dp', window, '5 0 1 2 3 4 5 6 7'),
                                 ('route-merge-dp', merge, '35 ABBAAB 1 2 3 4 5 6')]:
            with self.subTest(name=name), tempfile.TemporaryDirectory() as tmp:
                header = (ROOT / 'library' / (name + '.hpp')).read_text(encoding='utf-8')
                (Path(tmp) / 'main.cpp').write_text(header + '\n' + body, encoding='utf-8')
                subprocess.run(FLAGS + ['main.cpp', '-o', 'solver'], cwd=tmp, check=True)
                actual = subprocess.check_output(['./solver'], cwd=tmp, text=True, timeout=5)
                self.assertEqual(actual.strip(), want)
