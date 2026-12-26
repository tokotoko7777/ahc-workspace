"""Compile the actual pasted headers, snippets and both numbered tree templates."""
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
GUIDE = (ROOT / 'docs/PATH_SEARCH.md').read_text(encoding='utf-8')
BFS, GRID, EDGE, JUMP = re.findall(r'```cpp\n(.*?)```', GUIDE, re.S)
FLAGS = ['g++', '-std=gnu++23', '-O2', '-Wall', '-Wextra', '-Werror']


def paste(name):
    return (ROOT / 'library' / (name + '.hpp')).read_text(encoding='utf-8') + '\n'


@unittest.skipUnless(shutil.which('g++'), 'GNU C++23 required')
class PathParts(unittest.TestCase):
    def test_references(self):
        with tempfile.TemporaryDirectory() as d:
            for name in ['path_parts_test.cpp', 'tree_beam_test.cpp']:
                with self.subTest(source=name):
                    exe = Path(d) / 'check'
                    subprocess.run([*FLAGS, ROOT / 'tests' / name, '-o', exe], check=True)
                    subprocess.run([exe], check=True, timeout=45)

    def test_paste_examples(self):
        with tempfile.TemporaryDirectory() as d:
            for header, example, expected in [('space-time-bfs', BFS, '0 0 1 2'),
                                               ('grid-flood64', GRID, '1 1'),
                                               ('lowlink', EDGE, '1 0')]:
                with self.subTest(header=header):
                    (Path(d) / 'main.cpp').write_text(paste(header) + example, encoding='utf-8')
                    subprocess.run([*FLAGS, 'main.cpp', '-o', 'solver'], check=True, cwd=d)
                    self.assertEqual(subprocess.check_output([Path(d) / 'solver'],
                                                            text=True, timeout=5).strip(), expected)

    def test_tree_templates(self):
        with tempfile.TemporaryDirectory() as d:
            main = Path(d) / 'main.cpp'
            for file, header in [('tree', 'tree-beam-search'),
                                 ('variable-cost-tree', 'cost-tree-beam-search')]:
                raw = (ROOT / 'template/beam' / (file + '.cpp')).read_text(encoding='utf-8')
                inc = f'#include "library/{header}.hpp"'
                self.assertEqual(raw.count(inc), 1)
                main.write_text(raw.replace(inc, paste(header)), encoding='utf-8')
                fail = subprocess.run(FLAGS + ['-fsyntax-only', 'main.cpp'], cwd=d,
                                      text=True, capture_output=True)
                self.assertNotEqual(fail.returncode, 0)
                self.assertIn('TODO', fail.stderr)
                before = raw[:raw.index('#error')]
                after = raw[raw.index('// ===== 探索部'):]
                for bundle, minimize in [(False, False), (True, False), (False, True)]:
                    with self.subTest(file=file, bundle=bundle, minimize=minimize):
                        problem = JUMP if not bundle else JUMP.replace('DEDUP = true', 'DEDUP = false')
                        source = before + problem + after
                        if minimize:
                            source = source.replace('bool MAXIMIZE = true', 'bool MAXIMIZE = false')
                        if bundle:
                            main.write_text(source, encoding='utf-8')
                            subprocess.run([sys.executable, ROOT / 'scripts/bundle.py',
                                            'main.cpp', '-o', 'submit.cpp'], check=True, cwd=d)
                        else:
                            main.write_text(source.replace(inc, paste(header)), encoding='utf-8')
                        subprocess.run([*FLAGS, 'submit.cpp' if bundle else 'main.cpp',
                                        '-o', 'solver'], check=True, cwd=d)
                        best, value = ('2 2', -97) if minimize else ('1 2 1', 14)
                        for args, data, moves, score in [
                                (['0'], '4 5 -100 6 3', '1 1 1 1', -86),
                                (['20', '0'], '4 5 -100 6 3', '1 1 1 1', -86),
                                ([], '4 5 -100 6 3', best, value),
                                (['20'], '4 5 -100 6 3', best, value),
                                (['20', '1'], '4 5 -100 6 3', best, value),
                                (['10'], '0', '', 0)]:
                            r = subprocess.run([Path(d) / 'solver', *args], input=data, text=True,
                                               capture_output=True, check=True, timeout=5)
                            self.assertEqual(r.stdout.strip(), moves)
                            self.assertIn(f'best={score}\n', r.stderr)

    def test_tree_without_fallback(self):
        for file, header in [('tree', 'tree-beam-search'),
                             ('variable-cost-tree', 'cost-tree-beam-search')]:
            with self.subTest(file=file):
                self.check_tree_without_fallback(file, header)

    def check_tree_without_fallback(self, file, header):
        raw = (ROOT / 'template/beam' / (file + '.cpp')).read_text(encoding='utf-8')
        # Use the same problem, omitting the entire make_fallback member.
        problem = JUMP[:JUMP.index('    std::pair<Score,')] + JUMP[JUMP.index('    void print_answer'):]
        source = raw[:raw.index('#error')] + problem + raw[raw.index('// ===== 探索部'):]
        source = source.replace(f'#include "library/{header}.hpp"', paste(header))
        data = '4 5 -100 6 3'
        with tempfile.TemporaryDirectory() as d:
            exe = Path(d) / 'solver'
            for minimize, partial in [(False, True), (True, True), (False, False)]:
                with self.subTest(minimize=minimize, partial=partial):
                    code = source
                    if minimize:
                        code = code.replace('MAXIMIZE = true', 'MAXIMIZE = false')
                        code = code.replace('DEDUP = true', 'DEDUP = false')
                    if not partial:
                        code = code.replace('PRINT_PARTIAL = true', 'PRINT_PARTIAL = false')
                    (Path(d) / 'main.cpp').write_text(code, encoding='utf-8')
                    subprocess.run([*FLAGS, 'main.cpp', '-o', exe], check=True, cwd=d)
                    best, value = ('2 2', -97) if minimize else ('1 2 1', 14)
                    cases = [
                        (0, 2, data, '', None),  # no layer selected
                        (8, 0, data, '', None),
                        (0, 2, '0', '', 0),  # complete empty path, even with printing disabled
                        (8, 2, data, best, value),
                    ]
                    if file == 'variable-cost-tree':
                        # A jump to 2 is pending when generation 1 becomes current.
                        # The next expansion merges the two paths to 2. From there
                        # we see a completion at 4 while generation 3 is current.
                        cases += [(1, 2, data, '1', None),
                                  (2, 2, data, '2' if minimize else '1 1', None),
                                  (3, 2, data, '2 2' if minimize else '1 1 2',
                                   -97 if minimize else -92)]
                    elif minimize:
                        cases.append((1, 2, data, '2', None))
                    else:
                        # With width 1 no solution is reached. With width 2 the negative
                        # completion is observed before pruning, even though it ranks last.
                        cases += [(1, 2, data, '1', None), (2, 1, data, '1 2', None),
                                  (2, 2, data, '2 2', -97)]
                    for depth, width, inp, moves, score in cases:
                        r = subprocess.run([exe, str(depth), str(width)], input=inp, text=True,
                                           capture_output=True, timeout=5)
                        if score is None and not partial:
                            self.assertEqual(r.returncode, 1)
                            self.assertEqual(r.stdout, '')
                            self.assertIn('no complete solution', r.stderr)
                        else:
                            self.assertEqual(r.returncode, 0, r.stderr)
                            self.assertEqual(r.stdout.strip(), moves)
                            expected = 'partial' if score is None else score
                            self.assertIn(f'best={expected}\n', r.stderr)


if __name__ == '__main__':
    unittest.main()
