// GNU C++23。順列・全部分集合・出力文字列の列挙で最適値を求め、復元結果も再採点する。
#include "../library/traveling-salesman.hpp"
#include "../library/knapsack.hpp"
#include "../library/shortest-superstring.hpp"

#include <algorithm>
#include <cassert>
#include <climits>
#include <cstddef>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace std;
mt19937 rng(20260901);
int pick(int n) { return static_cast<int>(rng() % n); }

template<class Error, class F>
void expect_error(F f) {
  try {
    f();
  } catch (const Error&) {
    return;
  }
  assert(false);
}

using Matrix = vector<vector<long long>>;

long long score(const Matrix& a, const vector<int>& tour) {
  if (tour.empty()) return 0;
  long long sum = a[tour.back()][tour.front()];
  for (size_t i = 1; i < tour.size(); ++i) sum += a[tour[i - 1]][tour[i]];
  return sum;
}

void check_tour(const Matrix& a, const TravelingSalesman::Result& r) {
  assert(r.tour.size() == a.size());
  assert(a.empty() || r.tour.front() == 0);
  auto ids = r.tour;
  sort(ids.begin(), ids.end());
  for (int i = 0; i < static_cast<int>(ids.size()); ++i) assert(ids[i] == i);
  assert(score(a, r.tour) == r.value);
}

void traveling_salesman() {
  for (int rep = 0; rep < 360; ++rep) {
    const int n = pick(10);
    Matrix a(n, vector<long long>(n));
    for (int i = 0; i < n; ++i)
      for (int j = 0; j < i; ++j) a[i][j] = a[j][i] = pick(20);
    vector<int> perm(n);
    iota(perm.begin(), perm.end(), 0);
    long long opt = score(a, perm);
    while (n > 1 && next_permutation(perm.begin() + 1, perm.end()))
      opt = min(opt, score(a, perm));

    auto x = TravelingSalesman::solve(a);
    auto y = TravelingSalesman::solve(a, 0);
    check_tour(a, x);
    check_tour(a, y);
    assert(x.optimal && x.value == opt && y.value >= opt);
    if (n > 1) assert(!y.optimal);
    assert(y.tour == TravelingSalesman::solve(a, 0).tour);
  }
  Matrix four{{0, 1, 5, 2}, {1, 0, 2, 9}, {5, 2, 0, 3}, {2, 9, 3, 0}};
  assert(TravelingSalesman::solve(four, 4).optimal);
  assert(!TravelingSalesman::solve(four, 3).optimal);
  Matrix big(65, vector<long long>(65, 0));
  auto r = TravelingSalesman::solve(big, INT_MAX);
  check_tour(big, r);
  assert(!r.optimal && r.value == 0);
  const long long d = LLONG_MAX / 2;
  assert(TravelingSalesman::solve({{0, d}, {d, 0}}).value == d * 2);
  expect_error<invalid_argument>([] { TravelingSalesman::solve({}, -1); });
  expect_error<invalid_argument>([] { TravelingSalesman::solve({{0, 1}, {2, 0}}); });
  expect_error<invalid_argument>([] { TravelingSalesman::solve({{0, 1}, {1}}); });
  expect_error<invalid_argument>([] { TravelingSalesman::solve({{0, -1}, {-1, 0}}); });
  expect_error<overflow_error>([] { TravelingSalesman::solve({{0, LLONG_MAX}, {LLONG_MAX, 0}}); });
}

using Items = vector<Knapsack::Item>;

void check_items(const Items& a, long long cap, const Knapsack::Result& r) {
  vector<bool> seen(a.size());
  long long w = 0, v = 0;
  for (int id : r.indices) {
    assert(0 <= id && id < static_cast<int>(a.size()) && !seen[id]);
    seen[id] = true;
    assert(a[id].weight <= cap - w);
    w += a[id].weight;
    v += a[id].value;
  }
  assert(r.weight == w && r.value == v && w <= cap);
}

void knapsack() {
  for (int rep = 0; rep < 700; ++rep) {
    const int n = pick(13), cap = pick(26);
    Items a(n);
    for (auto& item : a) item = {pick(12), pick(30) - 6};
    long long opt = 0;
    for (int mask = 0; mask < (1 << n); ++mask) {
      long long w = 0, v = 0;
      for (int i = 0; i < n; ++i) {
        if (!(mask >> i & 1)) continue;
        w += a[i].weight;
        v += a[i].value;
      }
      if (w <= cap) opt = max(opt, v);
    }
    auto x = Knapsack::solve(a, cap);
    auto y = Knapsack::solve(a, cap, 0);
    check_items(a, cap, x);
    check_items(a, cap, y);
    assert(x.optimal && x.value == opt);
    assert(y.value <= opt && 2 * y.value >= opt);
    if (y.optimal) assert(y.value == opt);
    assert(y.indices == Knapsack::solve(a, cap, 0).indices);
  }
  Items trap{{10, 60}, {20, 100}, {30, 120}};
  auto exact = Knapsack::solve(trap, 50, 153);
  auto approx = Knapsack::solve(trap, 50, 152);
  assert(exact.optimal && exact.value == 220);
  assert(!approx.optimal && approx.value == 160);
  Items single{{0, 7}, {1, 2}, {100, 100}, {0, -5}};
  auto s = Knapsack::solve(single, 100, 0);
  check_items(single, 100, s);
  assert(!s.optimal && s.value == 107);
  assert(Knapsack::solve(single, 0).value == 7);
  Items huge{{LLONG_MAX, 9}, {LLONG_MAX - 1, 8}, {1, 2}};
  auto h = Knapsack::solve(huge, LLONG_MAX, LLONG_MAX);
  check_items(huge, LLONG_MAX, h);
  assert(!h.optimal && h.value == 10);
  Items high{{LLONG_MAX, LLONG_MAX}, {LLONG_MAX - 1, LLONG_MAX - 1}};
  auto g = Knapsack::solve(high, LLONG_MAX);
  check_items(high, LLONG_MAX, g);
  assert(g.value == LLONG_MAX);
  expect_error<invalid_argument>([] { Knapsack::solve({{-1, 3}}, 1); });
  expect_error<invalid_argument>([] { Knapsack::solve({}, -1); });
  expect_error<invalid_argument>([] { Knapsack::solve({}, 1, -1); });
  expect_error<overflow_error>([] { Knapsack::solve({{0, LLONG_MAX}, {1, 1}}, 1); });
}

bool covers(const vector<string>& words, const string& text) {
  for (const auto& s : words) if (text.find(s) == string::npos) return false;
  return true;
}

// 入力語の並べ方に依存せず、短い二進文字列から順に出力そのものを試す。
size_t brute_length(const vector<string>& words) {
  for (int len = 0; len <= 15; ++len) {
    string text(len, 'a');
    for (int mask = 0; mask < (1 << len); ++mask) {
      for (int i = 0; i < len; ++i) text[i] = (mask >> i & 1) ? 'a' : 'b';
      if (covers(words, text)) return text.size();
    }
  }
  throw logic_error("binary test case too long");
}

void shortest_superstring() {
  for (int rep = 0; rep < 480; ++rep) {
    vector<string> words(pick(6));
    for (auto& s : words) {
      s.resize(pick(4));
      for (char& c : s) c = pick(2) ? 'a' : 'b';
    }
    const auto opt = brute_length(words);
    auto x = ShortestSuperstring::solve(words);
    auto y = ShortestSuperstring::solve(words, 0);
    assert(covers(words, x.text) && covers(words, y.text));
    assert(x.optimal && x.value == opt && x.text.size() == opt);
    assert(y.value == y.text.size() && y.value >= opt);
    if (y.optimal) assert(y.value == opt);
    assert(y.text == ShortestSuperstring::solve(words, 0).text);
  }
  vector<string> example{"catgc", "ctaagt", "gcta", "ttca", "atgcatc", "", "gcta", "taag"};
  auto r = ShortestSuperstring::solve(example, 5);
  assert(r.optimal && r.value == 16 && covers(example, r.text));
  assert(!ShortestSuperstring::solve(example, 4).optimal);
  assert(ShortestSuperstring::solve({"", "", ""}).text.empty());
  assert(ShortestSuperstring::solve({"aba", "ababa", "b", "ababa"}).text == "ababa");
  vector<string> bytes{string("a\0b", 3), string("\0bc", 3)};
  assert(ShortestSuperstring::solve(bytes).text == string("a\0bc", 4));
  vector<string> big;
  for (int i = 0; i < 65; ++i) big.push_back(to_string(100 + i));
  auto approx = ShortestSuperstring::solve(big, INT_MAX);
  assert(!approx.optimal && covers(big, approx.text) && approx.text.size() == approx.value);
  expect_error<invalid_argument>([] { ShortestSuperstring::solve({}, -1); });
}
}  // namespace

int main() {
  traveling_salesman();
  knapsack();
  shortest_superstring();
}
