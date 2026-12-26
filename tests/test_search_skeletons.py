"""Fill only the numbered problem section. Neither test problem uses a route."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
SOURCES = {'full': 'sa/full-score.cpp', 'delta': 'sa/delta.cpp',
           'simple': 'beam/simple.cpp', 'action': 'beam/action.cpp'}
FLAGS = ['g++', '-std=gnu++23', '-O2', '-Wall', '-Wextra', '-Werror', '-pedantic']

# Distribute b units among n projects. Each project has a nonlinear reward table.
BUDGET = r'''
struct Problem {
    using Score = long long;
    using State = std::vector<int>;
    struct Move { int from, to; };
    int n, b;
    std::vector<std::vector<Score>> value;
    bool read_input() {
        if (!(std::cin >> n >> b)) return false;
        value.assign(n, std::vector<Score>(b + 1));
        for (auto& row : value) for (auto& v : row) std::cin >> v;
        return bool(std::cin);
    }
    State make_initial_state() const { State s(n); s[0] = b; return s; }
    bool can_search(const State&) const { return b > 0; }
    Score full_score(const State& s) const {
        Score v = 0;
        for (int i = 0; i < n; ++i) v += value[i][s[i]];
        return v;
    }
    Score evaluate(const State& s) const { return full_score(s); }
    std::optional<Move> propose_move(const State& s, std::mt19937_64& rng, double) const {
        if (n == 1) return std::nullopt;
        int i = rng() % n;
        while (!s[i]) i = (i + 1) % n;
        return Move{i, int((i + 1 + rng() % (n - 1)) % n)};
    }
    std::optional<Score> evaluate_move(const State& s, const Move& m) const {
        auto [i, j] = m;
        return value[i][s[i]-1] - value[i][s[i]] + value[j][s[j]+1] - value[j][s[j]];
    }
    void apply_move(State& s, const Move& m) const { --s[m.from]; ++s[m.to]; }
    std::optional<State> propose_candidate(const State& s, std::mt19937_64& rng, double t) const {
        auto m = propose_move(s, rng, t);
        if (!m) return std::nullopt;
        auto child = s;
        apply_move(child, *m);
        return child;
    }
    void print_answer(const State& s) const {
        for (int x : s) std::cout << x << ' ';
        std::cout << '\n';
    }
};
'''

# Choose a subsequence of k elements. Output a binary string. Cut branches that
# cannot finish. The empty prefix is complete only for the empty input.
SUBSEQ = r'''
struct Problem {
    using Score = long long;
    using Rank = Score;
    using Action = char;
    struct State { int i = 0, taken = 0; Score value = 0; std::string bits; };
    int n, k;
    std::vector<Score> v;
    bool read_input() {
        if (!(std::cin >> n >> k)) return false;
        v.resize(n);
        for (auto& x : v) std::cin >> x;
        return bool(std::cin);
    }
    State make_initial_state() const { return {}; }
    std::optional<Score> final_score(const State& s) const {
        if (s.i == n && s.taken == k) return s.value;
        return std::nullopt;
    }
    std::vector<Action> generate_actions(const State& s) const {
        std::vector<Action> a;
        if (k == 0) return a;  // only the fallback is needed
        if (s.taken + n - s.i > k) a.push_back('0');
        if (s.taken < k) a.push_back('1');
        return a;
    }
    void apply_action(State& s, Action a) const {
        if (a == '1') { s.value += v[s.i]; ++s.taken; }
        ++s.i;
    }
    std::string fallback() const { return std::string(k, '1') + std::string(n-k, '0'); }
'''
SIMPLE_FALLBACK = r'''
    State make_fallback() const {
        State s;
        s.bits = fallback();
        for (char a : s.bits) apply_action(s, a);
        return s;
    }
'''
SIMPLE = SUBSEQ + SIMPLE_FALLBACK + r'''
    std::vector<State> generate_children(const State& s) const {
        std::vector<State> children;
        for (char a : generate_actions(s)) {
            auto child = s;
            child.bits += a;
            apply_action(child, a);
            children.push_back(std::move(child));
        }
        return children;
    }
    Rank rank_score(const State& s) const { return s.value; }
    void print_answer(const State& s) const { std::cout << s.bits << '\n'; }
};
'''
ACTION_FALLBACK = r'''
    std::vector<Action> make_fallback() const {
        auto bits = fallback();
        return {bits.begin(), bits.end()};
    }
'''
ACTION = SUBSEQ + ACTION_FALLBACK + r'''
    using Key = int;  // At fixed depth only the number taken affects the suffix.
    struct Hash { std::size_t operator()(int) const { return 0; } };
    struct Evaluation {
        Rank rank;
        std::optional<Score> final_score;
        std::optional<std::pair<Key, Score>> merge;
    };
    Evaluation evaluate_action(const State& s, Action a) const {
        Score score = s.value + (a == '1' ? v[s.i] : 0);
        if (s.i + 1 == n) return {0, score, std::nullopt};
        return {score, std::nullopt, std::pair{s.taken + (a == '1'), score}};
    }
    void print_answer(const std::vector<Action>& a) const {
        std::cout << std::string(a.begin(), a.end()) << '\n';
    }
};
'''


def source_for(name):
    return (ROOT / 'template' / SOURCES[name]).read_text(encoding='utf-8')


def filled(name):
    source = source_for(name)
    problem = {'simple': SIMPLE, 'action': ACTION}.get(name, BUDGET)
    return source[:source.index('#error')] + problem + '\n' + source[source.index('// ===== 探索部'):]


def solve(exe, data, *args):
    result = subprocess.run([str(exe), *map(str, args)], input=data, capture_output=True,
                            text=True, check=True, timeout=10)
    stats = {k: int(v) for k, v in (word.split('=') for word in result.stderr.split())}
    return result.stdout.strip(), stats


@unittest.skipUnless(shutil.which('g++'), 'requires GNU C++23')
class Skeletons(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        tmp = tempfile.TemporaryDirectory()
        cls.addClassCleanup(tmp.cleanup)
        cls.cwd = Path(tmp.name)
        for name in SOURCES:
            (cls.cwd / 'main.cpp').write_text(filled(name), encoding='utf-8')
            flags = ['-DAHC_VERIFY'] if name == 'delta' else []
            subprocess.run([*FLAGS, *flags, 'main.cpp', '-o', name], cwd=cls.cwd, check=True)
            if name in ('simple', 'action'):
                minimize = filled(name).replace('bool MAXIMIZE = true', 'bool MAXIMIZE = false')
                (cls.cwd / 'main.cpp').write_text(minimize, encoding='utf-8')
                subprocess.run([*FLAGS, '-DAHC_VERIFY', 'main.cpp', '-o', name + '_min'],
                               cwd=cls.cwd, check=True)

    def test_unfilled_copy_diagnoses_problem(self):
        index = (ROOT / 'template/README.md').read_text(encoding='utf-8')
        for name, path in SOURCES.items():
            with self.subTest(name=name):
                source = source_for(name)
                self.assertIn(f']({path})', index)
                self.assertIn(f'https://github.com/tokotoko7777/ahc-workspace/blob/docs/ahc-search-skeletons/template/{path}', source)
                self.assertNotRegex(source, r'(?m)^\s*#include\s*"')
                (self.cwd / 'main.cpp').write_text(source, encoding='utf-8')
                proc = subprocess.run([*FLAGS, '-fsyntax-only', 'main.cpp'], cwd=self.cwd,
                                      capture_output=True, text=True)
                self.assertNotEqual(proc.returncode, 0)
                self.assertIn('Problem 未設定', proc.stderr)

    def test_budget_scale_and_evaluation_count(self):
        rows = [[0, 1, 3, 4, 8], [0, -4, 12, 10, 19], [0, -1, 7, 9, 6]]
        for attempts in (0, 1, 500):
            reference = None
            for scale in (1, 10**3, 10**9):
                data = '3 4\n' + ' '.join(str(x * scale) for row in rows for x in row)
                result = solve(self.cwd / 'full', data, attempts)
                self.assertEqual(result, solve(self.cwd / 'delta', data, attempts))
                output, stats = result
                s = list(map(int, output.split()))
                self.assertEqual(len(s), 3)
                self.assertEqual(sum(s), 4)
                self.assertGreaterEqual(min(s), 0)
                self.assertEqual(stats['evaluated'], attempts)
                score = sum(row[x] for row, x in zip(rows, s))
                self.assertGreaterEqual(score, rows[0][4])
                self.assertEqual(stats['best_score'], score * scale)
                observed = s, score, stats['accepted']
                if reference is None:
                    reference = observed
                self.assertEqual(reference, observed)
            if attempts == 500:
                self.assertGreater(score, rows[0][4])

    def test_flat_missing_and_terminal_moves(self):
        for name in ('full', 'delta'):
            for data, output, steps, evaluated in [('2 1\n0 0 0 0', '1 0', 20, 20),
                                                   ('1 2\n0 1 7', '2', 20, 0),
                                                   ('2 0\n0 0', '0 0', 0, 0)]:
                answer, stats = solve(self.cwd / name, data, 20)
                self.assertEqual((answer, stats['steps'], stats['evaluated'], stats['accepted']),
                                 (output, steps, evaluated, evaluated))

    def test_beam_direction_with_one_setting(self):
        for name in ('simple', 'action'):
            for minimize in (True, False):
                exe = self.cwd / (name + '_min' if minimize else name)
                # Both directions see identical input and break the first tie by
                # skipping 0. A wider beam also compares candidates with the same key.
                data = '4 1\n0 -8 7 -5'
                expected = ('0100', -8) if minimize else ('0010', 7)
                for width in (1, 16):
                    bits, stats = solve(exe, data, 4, width)
                    self.assertEqual((bits, stats['best_score']), expected)
                    if name == 'action' and width == 16:
                        self.assertGreater(stats['duplicates'], 0)
                for limit, width in ((0, 5), (5, 0)):
                    bits, stats = solve(exe, data, limit, width)
                    self.assertEqual((bits, stats['best_score']), ('1000', 0))
                # Avoid negating any score, including the smallest signed integer.
                data = f'2 1\n0 {-2**63}'
                bits, stats = solve(exe, data, 2, 2)
                self.assertEqual((bits, stats['best_score']),
                                 ('01', -2**63) if minimize else ('10', 0))

    def test_beams_without_fallback(self):
        data = '4 1\n0 -8 7 -5'
        for name, fallback in [('simple', SIMPLE_FALLBACK), ('action', ACTION_FALLBACK)]:
            source = filled(name).replace(fallback, '')
            # Force a dead end after two actions for k=0.
            source = source.replace('if (k == 0)', 'if (k == 0 && s.i == 2)')
            for minimize, partial in [(False, True), (True, True), (False, False)]:
                with self.subTest(name=name, minimize=minimize, partial=partial):
                    code = source
                    if minimize:
                        code = code.replace('MAXIMIZE = true', 'MAXIMIZE = false')
                    if not partial:
                        code = code.replace('PRINT_PARTIAL = true', 'PRINT_PARTIAL = false')
                    exe = self.cwd / 'no_fallback'
                    (self.cwd / 'main.cpp').write_text(code, encoding='utf-8')
                    subprocess.run([*FLAGS, '-DAHC_VERIFY', 'main.cpp', '-o', exe],
                                   cwd=self.cwd, check=True)
                    for depth, width, inp, bits in [
                            (0, 16, data, ''), (4, 0, data, ''),
                            (2, 16, data, '01' if minimize else '00'),
                            (3, 16, data, '010' if minimize else '001'),
                            (8, 16, '4 0\n9 8 7 6', '00')]:
                        r = subprocess.run([exe, str(depth), str(width)], input=inp, text=True,
                                           capture_output=True, timeout=5)
                        if partial:
                            self.assertEqual(r.returncode, 0, r.stderr)
                            self.assertEqual(r.stdout, bits + '\n')
                            self.assertIn('best_score=partial\n', r.stderr)
                        else:
                            self.assertEqual(r.returncode, 1)
                            self.assertEqual(r.stdout, '')
                            self.assertIn('no complete solution', r.stderr)
                    for inp, depth, expected in [
                            ('0 0', 0, ('', 0)),
                            (data, 4, ('0100', -8) if minimize else ('0010', 7)),
                            ('3 1\n-9 -5 -3', 3, ('100', -9) if minimize else ('001', -3))]:
                        bits, stats = solve(exe, inp, depth, 16)
                        self.assertEqual((bits, stats['best_score']), expected)

    def test_subsequence_legal_best_and_stop(self):
        for name in ('simple', 'action'):
            for values, k in [([], 0), ([4, 5], 0), ([-6, -8, -2, -1], 2),
                              ([3, 3, 3, 3], 2), ([0, -5, 10, 8, -3, 9], 3)]:
                n = len(values)
                data = f'{n} {k}\n' + ' '.join(map(str, values))
                for limit in {0, max(0, n - 1), n}:
                    bits, stats = solve(self.cwd / name, data, limit, 64)
                    self.assertEqual((len(bits), bits.count('1')), (n, k))
                    self.assertTrue(set(bits) <= set('01'))
                    actual = sum(x for x, c in zip(values, bits) if c == '1')
                    self.assertEqual(actual, stats['best_score'])
                    expected = sum(sorted(values, reverse=True)[:k]) if limit == n else sum(values[:k])
                    self.assertEqual(actual, expected)
                    if k == 0:
                        self.assertEqual(stats['generated'], 0)
                    if name == 'action' and n == 6 and limit == n:
                        self.assertGreater(stats['duplicates'], 0)
