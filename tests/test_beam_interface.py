"""Paste the same README problem into each beam and replay its answer."""
from pathlib import Path
import random
import re
import shutil
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
BEAMS = ROOT / 'template/beam'
NAMES = ('simple', 'action', 'tree', 'variable-cost-tree')
SAMPLE = [3, -6, 8, 4, -8, -9]
FLAGS = ['g++', '-std=gnu++23', '-O2', '-Wall', '-Wextra', '-Werror', '-pedantic']


def compile_example(directory, name, mode, extra='', *flags, rank=None, omit_keys=False):
    guide = (BEAMS / 'README.md').read_text(encoding='utf-8')
    example = re.search(r'```cpp\n(.*?)```', guide, re.S).group(1)
    example = example.replace('MODE = Mode::MinTurns;', f'MODE = Mode::{mode};')
    if rank:
        example = example.replace('return s.points;', f'return {rank};', 1)
    if omit_keys:
        example = example[:example.index('    static constexpr bool DEDUP')] + '};\n'
    if extra:
        example = example[:example.rindex('};')] + extra + '\n};\n'
    source = (BEAMS / (name + '.cpp')).read_text(encoding='utf-8')
    main = source[:source.index('constexpr bool MAXIMIZE')] + example + '\n'
    main += source[source.index('// ===== 探索部'):]
    Path(directory, 'main.cpp').write_text(main, encoding='utf-8')
    exe = Path(directory, 'solver')
    subprocess.run([*FLAGS, *flags, '-I', ROOT, 'main.cpp', '-o', exe], cwd=directory, check=True)
    return exe


def run(exe, points, turns, limit=10, width=64, check=True):
    data = f'{len(points)} {turns}\n' + ' '.join(map(str, points)) + '\n'
    return subprocess.run([exe, str(limit), str(width)], input=data, text=True,
                          capture_output=True, check=check, timeout=5)


def exhaustive(points, turns, mode):
    scores = []

    def visit(pos, t, score):
        if mode == 'MinTurns':
            if pos == len(points):
                scores.append(t)
        elif mode == 'MaxByT' or t == turns:
            scores.append(score)
        if mode != 'MinTurns' and t >= turns:
            return
        for jump in (1, 2):
            if pos + jump <= len(points):
                visit(pos + jump, t + 1, score + points[pos + jump - 1])

    visit(0, 0, 0)
    return (min if mode == 'MinTurns' else max)(scores, default=None)


@unittest.skipUnless(shutil.which('g++'), 'requires GNU C++23')
class BeamInterface(unittest.TestCase):
    def test_same_problem_and_objectives(self):
        rng = random.Random(1234)
        cases = [([], 0), ([-2, -5], 1), ([0, -1], 0), ([5], 2)]
        cases += [([rng.randint(-9, 9) for _ in range(n)], rng.randrange(n + 2))
                  for n in range(1, 10)]
        examples = {'MinTurns': ('2 2 2', 3), 'MaxByT': ('1 2 1', 15), 'MaxAtT': ('1 1 1 1', 9)}
        with tempfile.TemporaryDirectory() as directory:
            for name in NAMES:
                for mode, (path, score) in examples.items():
                    with self.subTest(name=name, mode=mode):
                        exe = compile_example(directory, name, mode)
                        result = run(exe, SAMPLE, 4)
                        self.assertEqual(result.stdout, path + '\n')
                        self.assertEqual(result.stderr.split('=')[-1].strip(), str(score))
                        empty = run(exe, SAMPLE, 4, limit=0)
                        self.assertEqual(empty.stdout, '\n')
                        self.assertEqual(empty.stderr.split('=')[-1].strip(),
                                         '0' if mode == 'MaxByT' else 'partial')
                        for points, turns in cases:
                            expected = exhaustive(points, turns, mode)
                            result = run(exe, points, turns)
                            reported = result.stderr.split('=')[-1].strip()
                            self.assertEqual(reported, 'partial' if expected is None else str(expected))
                            moves = list(map(int, result.stdout.split()))
                            pos = total = 0
                            for jump in moves:
                                self.assertIn(jump, (1, 2))
                                pos += jump
                                self.assertLessEqual(pos, len(points))
                                total += points[pos - 1]
                            if mode == 'MinTurns':
                                self.assertEqual((pos, len(moves)), (len(points), expected))
                            else:
                                self.assertLessEqual(len(moves), turns)
                                if expected is not None:
                                    self.assertEqual(total, expected)
                                    if mode == 'MaxAtT':
                                        self.assertEqual(len(moves), turns)

    def test_action_preview_and_score_before_pruning(self):
        # A width-one beam ranks smaller jumps first. The discarded jump still scores.
        extra = r"""
    std::tuple<Score, std::optional<Score>, Key>
    evaluate_move(const State& s, const Move& m) const {
        int pos = s.pos + m.jump;
        Score points = s.points + reward[pos];
        return {-pos, points, pos};
    }
"""
        with tempfile.TemporaryDirectory() as directory:
            for flags in [(), ('-DAHC_VERIFY',)]:
                exe = compile_example(directory, 'action', 'MaxByT', extra, *flags, rank='-s.pos')
                result = run(exe, [1, 5], 1, width=1)
                self.assertEqual(result.stdout, '2\n')
                self.assertIn('best_score=5', result.stderr)

    def test_pile_example_round_trip(self):
        guide = (BEAMS / 'README.md').read_text(encoding='utf-8')
        snippet = re.findall(r'```cpp\n(.*?)```', guide, re.S)[1]
        source = r"""
#include <cassert>
#include <vector>
struct Problem {
""" + snippet + r"""
};
int main() {
    Problem p;
    p.dist_to = {{0, 1, 2}, {1, 0, 1}, {2, 1, 0}, {1, 0, 1}};
    Problem::State s{{{0, 1, 2}, {3}, {}}, 3, 2, 0};
    auto initial = s;
    Problem::Move first{0, 1, 2}, second{1, 2, 1};
    p.apply_move(s, first);
    assert((s.pile[1] == std::vector<int>{3, 1, 2}));
    assert(s.dist == 1 && s.wrong == 1 && s.turn == 1);
    p.apply_move(s, second);
    assert(s.dist == 0 && s.wrong == 0 && s.turn == 2);
    p.revert_move(s, second);
    assert(s.dist == 1 && s.wrong == 1 && s.turn == 1);
    p.revert_move(s, first);
    assert(s.pile == initial.pile && s.dist == 3 && s.wrong == 2 && s.turn == 0);
}
"""
        with tempfile.TemporaryDirectory() as directory:
            exe = Path(directory, 'solver')
            subprocess.run([*FLAGS, '-x', 'c++', '-', '-o', exe], input=source, text=True, check=True)
            subprocess.run([exe], check=True, timeout=5)

    def test_optional_keys_and_fallback_score(self):
        extra = r"""
    std::pair<Score, std::vector<Move>> make_fallback() const { return {n == 2 ? 0 : 42, {}}; }
"""
        with tempfile.TemporaryDirectory() as directory:
            for name in NAMES:
                with self.subTest(name=name):
                    exe = compile_example(directory, name, 'MaxByT', extra, omit_keys=True)
                    self.assertEqual(run(exe, [4, 2], 2).stdout, '1 1\n')
                    result = run(exe, SAMPLE, 4, check=False)
                    self.assertEqual((result.returncode, result.stdout), (1, ''))
                    self.assertIn('make_fallback', result.stderr)
