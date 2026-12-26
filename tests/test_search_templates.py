"""Check standalone GNU C++23 copies, including the paths actually printed."""
from pathlib import Path
import random
import re
import shutil
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
ROUTE = ROOT / 'examples/route'
SOURCES = {
    'full': 'sa/full-score.cpp',
    'delta': 'sa/delta.cpp',
    'simple': 'beam/simple.cpp',
    'action': 'beam/action.cpp',
}


def distance(points, path):
    return sum(abs(points[a][0] - points[b][0]) + abs(points[a][1] - points[b][1])
                for a, b in zip(path, path[1:]))


def beam_reference(points, width, limit, dedup):
    """Copy full paths, sort all children, then take the first path per exact key."""
    n = len(points)
    best = list(range(n))
    beam = [[]] if n else []
    depth = generated = duplicates = kept = 0
    while beam and width > 0 and depth < limit:
        children = []
        for path in beam:
            for a in range(n):
                if a in path:
                    continue
                generated += 1
                child = path + [a]
                if len(child) == n:
                    if distance(points, child) < distance(points, best):
                        best = child
                # Recording a score and selecting a layer are independent.
                children.append(child)
        if not children:
            break
        children.sort(key=lambda path: distance(points, path))
        if dedup:
            unique = {}
            for path in children:
                unique.setdefault((frozenset(path), path[-1]), path)
            duplicates += len(children) - len(unique)
            children = list(unique.values())
        beam = children[:width]
        kept += len(beam)
        depth += 1
    stats = dict(depth=depth, generated=generated, kept=kept, best_score=distance(points, best))
    if dedup:
        stats['duplicates'] = duplicates
    return best, stats


def cases():
    yield []
    yield [(2, 0)]
    yield [(0, 0), (5, -1)]
    yield [(1, 1)] * 6  # equal scores, distinct cities
    yield [(0, 0), (10**9, -10**9), (1, 2), (-10**9, 10**9)]
    rng = random.Random(1234)
    for n in range(3, 10):
        for _ in range(3):
            yield [(rng.randrange(-6, 7), rng.randrange(-6, 7)) for _ in range(n)]


@unittest.skipUnless(shutil.which('g++'), 'requires GNU C++23')
class SearchTemplates(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        folder = tempfile.TemporaryDirectory()
        cls.addClassCleanup(folder.cleanup)
        cls.cwd = Path(folder.name)

        def build(name, source, *flags):
            (cls.cwd / 'main.cpp').write_text(source, encoding='utf-8')
            subprocess.run(['g++', '-std=gnu++23', '-O2', '-Wall', '-Wextra', '-Werror',
                            '-pedantic', *flags, 'main.cpp', '-o', name], cwd=cls.cwd, check=True)

        for name, path in SOURCES.items():
            source = (ROUTE / path).read_text(encoding='utf-8')
            build(name, source)
            if name == 'delta':
                build('checked', source, '-DAHC_VERIFY')
            if name == 'action':
                build('collision', source, '-DAHC_FORCE_COLLISION', '-DAHC_VERIFY')
                build('plain', source.replace('bool DEDUP = true', 'bool DEDUP = false'))

    def solve(self, name, points, *args):
        data = str(len(points)) + '\n' + ''.join(f'{x} {y}\n' for x, y in points)
        proc = subprocess.run([str(self.cwd / name), *map(str, args)], cwd=self.cwd, input=data,
                              text=True, capture_output=True, check=True, timeout=10)
        self.assertEqual(len(proc.stdout.splitlines()), 1)
        path = list(map(int, proc.stdout.split()))
        self.assertEqual(sorted(path), list(range(len(points))))
        stats = {k: int(v) for k, v in (word.split('=') for word in proc.stderr.split())}
        # Beam examples minimize the natural distance. SA examples still maximize -distance.
        length = distance(points, path)
        self.assertEqual(stats['best_score'], -length if name in ('full', 'delta', 'checked') else length)
        self.assertLessEqual(length, distance(points, list(range(len(points)))))
        return path, stats

    def test_documented_copy_and_sample(self):
        index = (ROUTE / 'README.md').read_text(encoding='utf-8')
        sample = re.search(r'```text\n(.*?)```', index, re.S).group(1).splitlines()
        points = [tuple(map(int, line.split())) for line in sample[1:]]
        self.assertEqual(len(points), int(sample[0]))
        for name, path in SOURCES.items():
            with self.subTest(name=name):
                self.assertIn(f']({path})', index)
                text = (ROUTE / path).read_text(encoding='utf-8')
                self.assertIn(f'https://github.com/tokotoko7777/ahc-workspace/blob/docs/ahc-search-skeletons/examples/route/{path}', text)
                template = (ROOT / 'template' / path).read_text(encoding='utf-8')
                marker = '// ===== 探索部（ここから下はそのまま） ====='
                self.assertEqual(text[text.index(marker):], template[template.index(marker):])
                self.assertNotRegex(text, r'(?m)^\s*#include\s*"')
                args = (5000,) if name in ('full', 'delta') else (len(points), 64)
                _, stats = self.solve(name, points, *args)
                self.assertEqual(stats['best_score'], -20 if name in ('full', 'delta') else 20)
                self.solve(name, points)  # submission entry point, wall clock

    def test_delta_and_reverse_swap_against_full(self):
        for points in cases():
            for steps in (0, 1, 1000):
                with self.subTest(points=points, steps=steps):
                    result = self.solve('full', points, steps)
                    self.assertEqual(result[1]['steps'], steps if len(points) >= 2 else 0)
                    self.assertEqual(result, self.solve('delta', points, steps))
                    self.assertEqual(result, self.solve('checked', points, steps))

    def test_same_width_and_exact_state_even_on_collision(self):
        for points in cases():
            for width in (1, 3, 16):
                with self.subTest(points=points, width=width):
                    args = (len(points), width)
                    simple = beam_reference(points, width, len(points), False)
                    action = beam_reference(points, width, len(points), True)
                    self.assertEqual(self.solve('simple', points, *args), simple)
                    self.assertEqual(self.solve('action', points, *args), action)
                    self.assertEqual(self.solve('collision', points, *args), action)
                    path, stats = self.solve('plain', points, *args)
                    self.assertEqual(stats.pop('duplicates'), 0)
                    self.assertEqual((path, stats), simple)

    def test_partial_depth_and_repeatability(self):
        points = [(i * 13 % 17, i % 3) for i in range(60)]
        for name in SOURCES:
            with self.subTest(name=name):
                result = self.solve(name, points, 1000)
                self.assertEqual(self.solve(name, points, 1000), result)
                if name in ('simple', 'action'):
                    self.assertEqual(result[1]['depth'], len(points))
                    self.assertLess(result[1]['best_score'], distance(points, list(range(60))))
                    for limit in (0, 1, 59):
                        path, stats = self.solve(name, points, limit, 3)
                        self.assertEqual(path, list(range(60)))
                        self.assertEqual(stats['depth'], limit)
