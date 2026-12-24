"""Check the published index and the exact text copied into a standalone main.cpp."""
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
LIB = ROOT / 'library'
HEADERS = sorted(LIB.rglob('*.hpp'))
INDEX = (LIB / 'README.md').read_text(encoding='utf-8')


class LibraryCatalog(unittest.TestCase):
    def test_each_header_has_one_catalog_row(self):
        entries = re.findall(r'^\| [^|\n]+ \| \[([^]]+\.hpp)\]\(([^)]+)\) \| `([^`]+)` \|$',
                             INDEX, re.M)
        self.assertCountEqual([link for _, link, _ in entries],
                              [p.relative_to(LIB).as_posix() for p in HEADERS])
        for label, link, usage in entries:
            with self.subTest(link=link):
                self.assertEqual(label, link)
                source = (LIB / link).read_text(encoding='utf-8')
                self.assertIn('https://github.com/tokotoko7777/', source)
                self.assertNotRegex(source, r'(?m)^\s*(#include\s*"|using\s+namespace\b)')
                self.assertNotRegex(usage, r'\b(?:ahc|polar)::')
                self.assertRegex(source, r'\b' + re.match(r'\w+', usage).group() + r'\b')

    def compile_run(self, text):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder)
            (path / 'main.cpp').write_text(text, encoding='utf-8')
            subprocess.run(['g++', '-std=gnu++23', '-Wall', '-Wextra', '-Werror',
                            'main.cpp', '-o', 'solver'], check=True, cwd=path)
            return subprocess.run([str(path / 'solver')], check=True, capture_output=True,
                                  text=True, timeout=10, cwd=path)

    @unittest.skipUnless(shutil.which('g++'), 'requires GNU C++23')
    def test_all_together_public_and_qualified_names(self):
        all_text = '\n'.join(p.read_text(encoding='utf-8') for p in HEADERS)
        self.compile_run(all_text + r'''
#include <cassert>
#include <type_traits>
struct Search {};
struct Stats {};
struct Piece {};
static_assert(std::is_same_v<Lowlink, ahc::Lowlink>);
static_assert(std::is_same_v<SpaceTimeBfs, ahc::SpaceTimeBfs>);
static_assert(std::is_same_v<PathReservations, ahc::PathReservations>);
static_assert(std::is_same_v<GridFlood64, ahc::GridFlood64>);
static_assert(std::is_same_v<RouteMergeDP, ahc::RouteMergeDP>);
static_assert(std::is_same_v<RouteWindowDP, ahc::RouteWindowDP>);
static_assert(std::is_same_v<ConflictAssignment, ahc::ConflictAssignment>);
static_assert(std::is_same_v<EdgeBatchDelta, ahc::EdgeBatchDelta>);
static_assert(std::is_same_v<SafeIntervalPath, ahc::SafeIntervalPath>);
static_assert(std::is_same_v<EdgeSwapDelta, ahc::EdgeSwapDelta>);
static_assert(std::is_same_v<MultiSourceBfsResult, ahc::MultiSourceBfsResult>);
static_assert(std::is_same_v<certified_order, ahc::certified_order>);
static_assert(std::is_same_v<SignedPiece<int>, ::polar::Piece<int>>);
static_assert(std::is_same_v<SignedPartition<int, int>, ::polar::Search<int, int>>);
static_assert(std::is_same_v<SignedPartitionStats, ::polar::Stats>);
int main() {
    Timer timer;
    assert(timer.elapsed_ms() >= 0);
    Lowlink g(3, {{0,1}, {1,2}});
    assert(g.is_articulation(1));
    auto r = multi_source_bfs({{1}, {0}}, {0});
    assert(r.distance[1] == 1);
    Random rng(42);
    auto p = distinct_pair(2, rng.engine);
    assert(p && p->first != p->second);
    auto order = merge_insertion_order(3, [](int i, int j){return (i>j)-(i<j);});
    assert(order.calls <= merge_insertion_bound(3));
    assert(order.ids == std::vector<int>({0,1,2}));
}
''')

    @unittest.skipUnless(shutil.which('g++'), 'requires GNU C++23')
    def test_opt_out_preserves_user_names(self):
        names = ['route-merge-dp', 'route-window-dp', 'conflict-assignment', 'safe-interval-path', 'edge-batch-delta',
                 'space-time-bfs', 'grid-flood64', 'lowlink', 'distinct-pair', 'edge-swap-delta', 'multi-source-bfs',
                 'merge-insertion-order', 'signed-comparison-partition']
        text = '\n'.join((LIB / (n + '.hpp')).read_text(encoding='utf-8') for n in names)
        self.compile_run('#define AHC_NO_SHORT_NAMES\n' + text + r'''
struct Lowlink {};
struct SpaceTimeBfs {};
struct PathReservations {};
struct GridFlood64 {};
struct EdgeBatchDelta {};
struct RouteMergeDP {};
struct RouteWindowDP {};
struct ConflictAssignment {};
struct SafeIntervalPath {};
struct EdgeSwapDelta {};
struct MultiSourceBfsResult {};
struct certified_order {};
struct SignedPartition {};
struct SignedPartitionStats {};
struct SignedPiece {};
int distinct_pair, multi_source_bfs, merge_insertion_order, merge_insertion_bound;
int main() {
    ahc::Lowlink g(1, {});
    ::polar::Stats stats{};
    return g.components() != 1 || stats.scanned != 0;
}
''')

    @unittest.skipUnless(shutil.which('g++'), 'requires GNU C++23')
    def test_timer_example(self):
        section, = [s for s in INDEX.split('\n## ') if '](timer.hpp)' in s and '```cpp' in s]
        example, = re.findall(r'```cpp\n(.*?)```', section, re.S)
        source = (LIB / 'timer.hpp').read_text(encoding='utf-8')
        run = self.compile_run(source + '\n' + example)
        self.assertEqual(run.stdout, '')
        self.assertGreaterEqual(int(run.stderr), 0)
