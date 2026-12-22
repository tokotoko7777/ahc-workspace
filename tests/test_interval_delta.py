"""Exercise the printed snippets, including the existing annealer's exact search code."""
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
FLAGS = ['g++', '-std=gnu++23', '-O2', '-Wall', '-Wextra', '-Werror']


def read(path):
    return (ROOT / path).read_text(encoding='utf-8')


@unittest.skipUnless(shutil.which('g++'), 'GNU C++23 required')
class IntervalDelta(unittest.TestCase):
    def test_references(self):
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / 'ref'
            subprocess.run(FLAGS + [ROOT / 'tests/interval_delta_test.cpp', '-o', exe], check=True)
            subprocess.run([exe], check=True, timeout=30)

    def test_documented_main(self):
        examples = re.findall(r'```cpp\n(.*?)```', read('docs/INTERVAL_AND_DELTA.md'), re.S)
        change, intervals, problem = examples
        anneal = read('template/sa/delta.cpp')
        filled = anneal[:anneal.index('#error')] + problem + anneal[anneal.index('// ===== 探索部'):]
        with tempfile.TemporaryDirectory() as tmp:
            for name, body, expected in [('edge-batch-delta', change, '2 1 0'),
                                         ('safe-interval-path', intervals, '3 101 1'),
                                         ('edge-batch-delta', filled, None)]:
                with self.subTest(part=name, anneal=expected is None):
                    source = read(f'library/{name}.hpp') + '\n' + body
                    (Path(tmp) / 'main.cpp').write_text(source, encoding='utf-8')
                    subprocess.run(FLAGS + ['-DAHC_VERIFY', 'main.cpp', '-o', 'solver'],
                                   cwd=tmp, check=True)
                    if expected is not None:
                        out = subprocess.check_output(['./solver'], text=True, cwd=tmp, timeout=5)
                        self.assertEqual(out.strip(), expected)
                        continue
                    for steps, score in [(0, 0), (500, 4)]:
                        p = subprocess.run(['./solver', str(steps)], text=True, cwd=tmp, timeout=5,
                                           check=True, capture_output=True,
                                           input='4 4 0 1 1 2 2 3 3 0\n')
                        x = list(map(int, p.stdout.split()))
                        self.assertEqual(len(x), 4)
                        self.assertTrue(set(x) <= {0, 1})
                        self.assertEqual(sum(x[i] != x[i-1] for i in range(4)), score)
                        self.assertIn(f'best_score={score}\n', p.stderr)
                        self.assertIn(f'evaluated={steps} ', p.stderr)


if __name__ == '__main__':
    unittest.main()
