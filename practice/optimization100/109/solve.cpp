// 109  当番表を生む引き継ぎ規則
#include "library/adaptive-operator-selector.hpp"
#include "library/simulated-annealing.hpp"
#include "library/best-keeper.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <random>
#include <utility>
#include <vector>

using namespace std;
using V = vector<int>;
using PI = pair<int, int>;
using VI = vector<vector<int>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);

  int n, l, s;
  cin >> n >> l >> s;
  V starts(s), goal(n);
  for (int& v : starts) cin >> v;
  for (int& v : goal) cin >> v;
  VI options(n);
  vector<PI> x(n);
  for (int i = 0; i < n; i++) {
    int k;
    cin >> k;
    options[i].resize(k);
    for (int& v : options[i]) cin >> v;
    x[i] = {options[i][0], options[i][0]};
  }
  // ① 提出するのは固定の規則。初日を変えて再実行する。
  auto evaluate = [&]() {
    int z = 0;
    for (int u : starts) {
      V count(n), last(n, -10);
      for (int t = 0; t < l; t++) {
        z += 5 * (t - last[u] < 3);
        last[u] = t;
        u = ++count[u] % 2 ? x[u].first : x[u].second;
      }
      for (int i = 0; i < n; i++) z += abs(count[i] - goal[i]);
    }
    return z;
  };
  int cur = evaluate();
  BestKeeper<int, vector<PI>> best(cur, x, false);
  mt19937 rng(109);
  SimulatedAnnealing sa(0.25 * l * s, 0.2, 25);
  AdaptiveOperatorSelector choose(3);
  for (int it = 0; it < 1600; it++) {
    // ② 近傍を抽選し、採用とは別に改善の有無を返す。
    int op = choose.select(rng), i = rng() % n;
    auto old = x[i];
    auto pick = [&]() { return options[i][rng() % options[i].size()]; };
    if (op == 0) {
      if (rng() % 2)
        x[i].first = pick();
      else
        x[i].second = pick();
    }
    if (op == 1) swap(x[i].first, x[i].second);
    if (op == 2) x[i] = {pick(), pick()};
    int z = evaluate();
    choose.record(op, z < best.best_score ? 1.0 : z < cur ? 0.25 : 0.0);
    if (sa.accept(cur - z, it / 1600.0)) {
      cur = z;
      best.update(cur, x);
    } else
      x[i] = old;
  }
  cout << best.best_score << endl;
  for (auto [a, b] : best.best_state) cout << a << " " << b << endl;
}
