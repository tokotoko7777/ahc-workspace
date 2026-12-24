// 082  干渉を断つ周波数
#include "library/edge-batch-delta.hpp"
#include "library/simulated-annealing.hpp"
#include "library/best-keeper.hpp"
#include <algorithm>
#include <iostream>
#include <random>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;
using V = vector<int>;
using PI = pair<int, int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, m;
  cin >> n >> m;
  vector<PI> e(m);
  V w(m), x(n);
  for (int j = 0; j < m; j++) cin >> e[j].first >> e[j].second >> w[j];
  EdgeBatchDelta graph(n, e);
  auto cost = [&](int j, int a, int b) { return a == b ? 0 : w[j]; };
  auto cache = graph.make_cache(x, cost);
  ll cur = cache.total;
  BestKeeper<ll, V> best(cur, x, true);
  mt19937 gen(123);
  SimulatedAnnealing sa(40, 0.1, 456);
  constexpr int steps = 6000;
  for (int s = 0; s < steps; s++) {
    int a = gen() % n, b = gen() % n;
    vector<PI> edit{{a, 1 - x[a]}};
    if (s % 2 && a != b) edit.emplace_back(b, 1 - x[b]);
    ll delta = graph.cached_delta(x, edit, cost, cache);
    // delta は新しい値 − 現在値。accept には改善幅を渡す。
    if (sa.accept(delta, double(s) / steps)) {
      graph.apply_cached(x, edit, cost, cache);
      cur += delta;
      best.update(cur, x);
    }
  }
  cout << best.best_score << endl;
  for (int v : best.best_state) cout << v << " ";
  cout << endl;
}
