// 小規模な独立の全探索と照合。探索上限ごとに解を再採点し、最適性の誤判定も検査する。
#include "../library/set-cover.hpp"
#include "../library/bin-packing.hpp"
#include "../library/makespan.hpp"

#include <algorithm>
#include <cassert>
#include <climits>
#include <optional>
#include <random>
#include <stdexcept>
#include <vector>

namespace {
using namespace std;
using Costs = vector<long long>;
using Sets = vector<vector<int>>;
mt19937 rng(7122026);
int pick(int n) { return static_cast<int>(rng() % n); }
constexpr int limits[] = {0, 1, 3, 10, 100000};

template <class Error = invalid_argument, class F>
void expect_error(F f) {
  try {
    f();
    assert(false);
  } catch (const Error&) {
  }
}

// 全ての部分集合を調べる。地点は 8 個以下。
optional<long long> cover_optimum(int n, const Sets& sets, const Costs& cost) {
  const int m = static_cast<int>(sets.size());
  vector<int> bits(m);
  for (int j = 0; j < m; ++j) for (int e : sets[j]) bits[j] |= 1 << e;
  optional<long long> best;
  for (int mask = 0; mask < (1 << m); ++mask) {
    int covered = 0;
    long long sum = 0;
    for (int j = 0; j < m; ++j) if (mask & (1 << j)) {
      covered |= bits[j];
      sum += cost[j];
    }
    if (covered == (1 << n) - 1 && (!best || sum < *best)) best = sum;
  }
  return best;
}

void set_cover() {
  assert(!SetCover::solve(1, {}, {}));
  assert(SetCover::solve(0, {}, {})->selected.empty());
  assert(SetCover::solve(2, {{0}, {0, 1}}, {1, 3}, 0)->selected == vector<int>{1});
  assert(SetCover::solve(1, {{0, 0}}, {LLONG_MAX})->value == LLONG_MAX);
  assert(SetCover::solve(3, {{0, 1}, {1, 2}}, {LLONG_MAX - 1, 1})->value == LLONG_MAX);
  const Sets sample{{0, 1}, {2}, {0, 1, 2}};
  const Costs prices{2, 4, 5};
  for (int limit : {0, 1}) {
    auto r = SetCover::solve(3, sample, prices, limit);
    assert(r && !r->optimal && r->value == 6);
  }
  assert(SetCover::solve(3, sample, prices)->value == 5);
  expect_error([] { SetCover::solve(-1, {}, {}); });
  expect_error([] { SetCover::solve(1, {{1}}, {3}); });
  expect_error([] { SetCover::solve(1, {{0}}, {}); });
  expect_error([] { SetCover::solve(1, {{0}}, {-1}); });
  expect_error([] { SetCover::solve(0, {}, {}, -1); });
  expect_error<overflow_error>([] { SetCover::solve(2, {{0}, {1}}, {LLONG_MAX, 1}); });

  for (int rep = 0; rep < 1200; ++rep) {
    const int n = pick(9), m = pick(11);
    Sets sets(m);
    Costs cost(m);
    for (int j = 0; j < m; ++j) {
      cost[j] = pick(11);
      for (int e = 0; e < n; ++e) if (pick(3) == 0) sets[j].push_back(e);
      if (!sets[j].empty() && pick(2)) sets[j].push_back(sets[j].front());
    }
    const auto optimum = cover_optimum(n, sets, cost);
    long long previous = LLONG_MAX;
    for (int limit : limits) {
      auto r = SetCover::solve(n, sets, cost, limit);
      assert(bool(r) == bool(optimum));
      if (!r) continue;
      vector<int> used(m), covered(n);
      long long price = 0;
      for (int j : r->selected) {
        assert(0 <= j && j < m && !used[j]);
        used[j] = 1;
        price += cost[j];
        for (int e : sets[j]) covered[e] = 1;
      }
      assert(find(covered.begin(), covered.end(), 0) == covered.end());
      assert(price == r->value && *optimum <= price && price <= previous);
      assert((!r->optimal || price == *optimum) && (limit < 100000 || r->optimal));
      previous = price;
    }
  }
}

// 1 箱に入る全ての部分集合を取り除く DP。
optional<int> packing_optimum(const Costs& weights, int capacity) {
  const int n = static_cast<int>(weights.size());
  vector<int> dp(1 << n, n + 1);
  vector<long long> sum(1 << n);
  dp[0] = 0;
  for (int mask = 1; mask < (1 << n); ++mask) {
    for (int i = 0; i < n; ++i) if (mask & (1 << i)) sum[mask] += weights[i];
    for (int s = mask; s; s = (s - 1) & mask)
      if (sum[s] <= capacity) dp[mask] = min(dp[mask], dp[mask ^ s] + 1);
  }
  if (dp.back() > n) return nullopt;
  return dp.back();
}

void bin_packing() {
  assert(BinPacking::solve({}, 1)->value == 0);
  assert(BinPacking::solve({0, 0, 0}, 1)->value == 1);
  assert(!BinPacking::solve({2}, 1));
  assert(BinPacking::solve({LLONG_MAX, LLONG_MAX - 1, 1}, LLONG_MAX)->value == 2);
  const Costs sample{6, 5, 3, 2, 2, 2};
  for (int limit : {0, 1}) {
    auto r = BinPacking::solve(sample, 10, limit);
    assert(r && !r->optimal && r->value == 3);
  }
  assert(BinPacking::solve(sample, 10)->value == 2);
  expect_error([] { BinPacking::solve({}, 0); });
  expect_error([] { BinPacking::solve({2, -1}, 1); });
  expect_error([] { BinPacking::solve({}, 1, -1); });

  for (int rep = 0; rep < 1000; ++rep) {
    const int n = pick(10), capacity = 1 + pick(15);
    Costs weights(n);
    for (auto& w : weights) w = pick(capacity + 1 + (rep % 5 == 0));
    const auto optimum = packing_optimum(weights, capacity);
    int previous = n;
    for (int limit : limits) {
      auto r = BinPacking::solve(weights, capacity, limit);
      assert(bool(r) == bool(optimum));
      if (!r) continue;
      assert(r->bin.size() == weights.size());
      assert(*optimum <= r->value && r->value <= previous);
      assert((!r->optimal || r->value == *optimum) && (limit < 100000 || r->optimal));
      vector<long long> load(r->value);
      vector<int> used(r->value);
      for (int i = 0; i < n; ++i) {
        const int b = r->bin[i];
        assert(0 <= b && b < r->value);
        used[b] = 1;
        load[b] += weights[i];
        assert(load[b] <= capacity);
      }
      assert(find(used.begin(), used.end(), 0) == used.end());
      previous = r->value;
    }
  }
}

// 機械番号を m 進数の各桁とみなし、全ての割当を生成する。
long long makespan_optimum(const Costs& duration, int machines) {
  int assignments = 1;
  for (size_t i = 0; i < duration.size(); ++i) assignments *= machines;
  long long best = LLONG_MAX;
  vector<long long> load(machines);
  for (int code = 0; code < assignments; ++code) {
    fill(load.begin(), load.end(), 0);
    int x = code;
    for (long long t : duration) {
      load[x % machines] += t;
      x /= machines;
    }
    best = min(best, *max_element(load.begin(), load.end()));
  }
  return best;
}

void makespan() {
  assert(Makespan::solve({}, 3).value == 0);
  assert(Makespan::solve({0, 0}, 2).value == 0);
  assert(Makespan::solve({LLONG_MAX - 1, 1}, 1).value == LLONG_MAX);
  assert(Makespan::solve({8, 9}, INT_MAX).value == 9);
  const Costs sample{3, 3, 2, 2, 2};
  for (int limit : {0, 1}) {
    auto r = Makespan::solve(sample, 2, limit);
    assert(!r.optimal && r.value == 7);
  }
  assert(Makespan::solve(sample, 2).value == 6);
  expect_error([] { Makespan::solve({}, 0); });
  expect_error([] { Makespan::solve({-1}, 1); });
  expect_error([] { Makespan::solve({}, 1, -1); });
  expect_error<overflow_error>([] { Makespan::solve({LLONG_MAX, 1}, 2); });

  for (int rep = 0; rep < 800; ++rep) {
    const int n = pick(9), machines = 1 + pick(4);
    Costs duration(n);
    for (auto& t : duration) t = pick(12);
    const long long optimum = makespan_optimum(duration, machines);
    long long previous = LLONG_MAX;
    for (int limit : limits) {
      auto r = Makespan::solve(duration, machines, limit);
      assert(r.machine.size() == duration.size());
      vector<long long> load(machines);
      for (int i = 0; i < n; ++i) {
        const int b = r.machine[i];
        assert(0 <= b && b < machines);
        load[b] += duration[i];
      }
      assert(*max_element(load.begin(), load.end()) == r.value);
      assert(optimum <= r.value && r.value <= previous);
      assert((!r.optimal || r.value == optimum) && (limit < 100000 || r.optimal));
      previous = r.value;
    }
  }
}
}  // namespace

int main() {
  set_cover();
  bin_packing();
  makespan();
}
