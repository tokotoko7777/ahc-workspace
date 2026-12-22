"""Copy the exact snippets and run the existing LNS with a fixed-end repair."""
from itertools import permutations
from pathlib import Path
import random
import re
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
FLAGS = ['g++', '-std=gnu++23', '-O2', '-Wall', '-Wextra', '-Werror']


def read(name):
    return (ROOT / name).read_text(encoding='utf-8')


def build(tmp, code):
    (Path(tmp) / 'main.cpp').write_text(code, encoding='utf-8')
    subprocess.run(FLAGS + ['-DAHC_VERIFY', 'main.cpp', '-o', 'solver'], cwd=tmp, check=True)


@unittest.skipUnless(shutil.which('g++'), 'GNU C++23 required')
class LocalRepair(unittest.TestCase):
    def test_references(self):
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / 'check'
            subprocess.run(FLAGS + [ROOT / 'tests/local_repair_test.cpp', '-o', exe], check=True)
            subprocess.run([exe], check=True, timeout=30)

    def test_pasted_main(self):
        route, assignment, edges = re.findall(r'```cpp\n(.*?)```', read('docs/LOCAL_REPAIR.md'), re.S)
        with tempfile.TemporaryDirectory() as tmp:
            for part, code, answer in [('route-window-dp', route, '0 2 3 1 4'),
                                       ('conflict-assignment', assignment, '3 0 2'),
                                       ('edge-batch-delta', edges, '-26 48')]:
                with self.subTest(part=part):
                    build(tmp, read(f'library/{part}.hpp') + '\n' + code)
                    out = subprocess.check_output(['./solver'], cwd=tmp, text=True, timeout=5)
                    self.assertEqual(out.strip(), answer)

    def test_window_lns(self):
        source = read('examples/route/window-lns.cpp')
        pasted = re.sub(r'^#include "(library/[^"]+)"$', lambda m: read(m[1]), source, flags=re.M)
        rng = random.Random(811)
        with tempfile.TemporaryDirectory() as tmp:
            build(tmp, pasted)
            for n in [2, 3, 5, 8, 10, 11, 27]:
                w = [[rng.randrange(-100, 101) for _ in range(n)] for _ in range(n)]
                data = str(n) + '\n' + '\n'.join(' '.join(map(str, row)) for row in w)
                run = subprocess.run(['./solver'], input=data, text=True, capture_output=True,
                                     cwd=tmp, check=True, timeout=5)
                route = list(map(int, run.stdout.split()))
                self.assertEqual(sorted(route), list(range(n)))
                self.assertEqual((route[0], route[-1]), (0, n-1))

                def score(path):
                    return sum(w[a][b] for a, b in zip(path, path[1:]))

                self.assertEqual(run.stderr.strip(), f'cost={score(route)} steps={0 if n==2 else 200}')
                self.assertLessEqual(score(route), score(range(n)))
                if n <= 10:
                    self.assertEqual(score(route), min(score((0,) + p + (n-1,))
                                                       for p in permutations(range(1, n-1))))
