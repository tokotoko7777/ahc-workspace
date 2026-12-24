// 083  基板の一列配置
#include "library/edge-swap-delta.hpp"
#include "library/simulated-annealing.hpp"
#include "library/best-keeper.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <numeric>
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
  iota(x.begin(), x.end(), 0);
  auto cost = [&](int j, int a, int b) { return w[j] * abs(a - b); };
  EdgeSwapDelta graph(n, e);
  ll cur = 0;
  for (int j = 0; j < m; j++) cur += cost(j, x[e[j].first], x[e[j].second]);
  BestKeeper<ll, V> best(cur, x, false);
  mt19937 gen(123);
  SimulatedAnnealing sa(200, 0.1, 456);
  constexpr int steps = 6000;
  for (int s = 0; s < steps; s++) {
    int a = gen() % n, b = gen() % n;
    ll delta = graph.delta(x, a, b, cost);
    // delta は新しい値 − 現在値。accept には改善幅を渡す。
    if (sa.accept(-delta, double(s) / steps)) {
      std::swap(x[a], x[b]);
      cur += delta;
      best.update(cur, x);
    }
  }
  cout << best.best_score << endl;
  for (int v : best.best_state) cout << v << " ";
  cout << endl;
}
