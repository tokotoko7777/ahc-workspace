// 088  納期の遅れを抑える
#include "library/simulated-annealing.hpp"
#include "library/best-keeper.hpp"
#include <algorithm>
#include <iostream>
#include <numeric>
#include <random>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;
using V = vector<int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n;
  cin >> n;
  V d(n), t(n), w(n), x(n);
  for (int i = 0; i < n; i++) cin >> t[i] >> d[i] >> w[i];
  iota(x.begin(), x.end(), 0);
  auto cost = [&](const V& v) {
    ll z = 0, time = 0;
    for (int j : v) {
      time += t[j];
      z += max(0LL, time - d[j]) * w[j];
    }
    return z;
  };
  ll cur = cost(x);
  BestKeeper<ll, V> best(cur, x, false);
  mt19937 gen(123);
  SimulatedAnnealing sa(300, 0.1, 456);
  constexpr int steps = 6000;
  for (int s = 0; s < steps; s++) {
    int a = gen() % n, b = gen() % n;
    V y = x;
    y.erase(y.begin() + a);
    y.insert(y.begin() + b, x[a]);
    ll delta = cost(y) - cur;
    // delta は新しい値 − 現在値。accept には改善幅を渡す。
    if (sa.accept(-delta, double(s) / steps)) {
      x = move(y);
      cur += delta;
      best.update(cur, x);
    }
  }
  cout << best.best_score << endl;
  for (int v : best.best_state) cout << v << " ";
  cout << endl;
}
