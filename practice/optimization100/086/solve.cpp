// 086  広告費を引いた到達価値
#include "library/coverage-counter.hpp"
#include "library/simulated-annealing.hpp"
#include "library/best-keeper.hpp"
#include <algorithm>
#include <iostream>
#include <random>
#include <string>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;
using V = vector<int>;
using VL = vector<long long>;
using VI = vector<vector<int>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, m;
  cin >> n >> m;
  VL w(m);
  for (auto& v : w) cin >> v;
  V c(n), x(n);
  VI a(n);
  for (int i = 0; i < n; i++) {
    string b;
    cin >> c[i] >> b;
    for (int j = 0; j < m; j++)
      if (b[j] == '1') a[i].push_back(j);
  }
  CoverageCounter<ll> cc(w);
  auto state = cc.make_state();
  ll cur = 0;
  BestKeeper<ll, V> best(cur, x, true);
  mt19937 gen(123);
  SimulatedAnnealing sa(30, 0.1, 456);
  constexpr int steps = 6000;
  for (int s = 0; s < steps; s++) {
    int i = gen() % n, sign = x[i] ? -1 : 1;
    cc.clear_delta();
    for (int j : a[i]) cc.add_delta(j, sign);
    ll delta = cc.score_delta(state) - sign * c[i];
    // delta は新しい値 − 現在値。accept には改善幅を渡す。
    if (sa.accept(delta, double(s) / steps)) {
      cc.apply_delta(state);
      x[i] ^= 1;
      cur += delta;
      best.update(cur, x);
    }
  }
  cout << best.best_score << endl;
  for (int v : best.best_state) cout << v << " ";
  cout << endl;
}
