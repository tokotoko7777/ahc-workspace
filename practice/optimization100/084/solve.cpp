// 084  試験日の衝突と希望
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
using VI = vector<vector<int>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, m, k;
  cin >> n >> m >> k;
  VI p(n, V(k));
  V x(n), w(m);
  for (auto& row : p)
    for (int& v : row) cin >> v;
  vector<PI> e(m);
  for (int j = 0; j < m; j++) cin >> e[j].first >> e[j].second >> w[j];
  EdgeBatchDelta graph(n, e);
  auto cost = [&](int id, int a, int b) { return w[id] * (a == b); };
  ll cur = 0;
  for (int i = 0; i < n; i++) {
    x[i] = i % k;
    cur += p[i][x[i]];
  }
  cur += graph.make_cache(x, cost).total;
  BestKeeper<ll, V> best(cur, x, false);
  mt19937 gen(123);
  SimulatedAnnealing sa(25, 0.1, 456);
  constexpr int steps = 6000;
  for (int s = 0; s < steps; s++) {
    int a = gen() % n, b = gen() % k;
    vector<PI> ed{{a, b}};
    ll delta = graph.delta(x, ed, cost) + p[a][b] - p[a][x[a]];
    // delta は新しい値 − 現在値。accept には改善幅を渡す。
    if (sa.accept(-delta, double(s) / steps)) {
      graph.apply(x, ed);
      cur += delta;
      best.update(cur, x);
    }
  }
  cout << best.best_score << endl;
  for (int v : best.best_state) cout << v << " ";
  cout << endl;
}
