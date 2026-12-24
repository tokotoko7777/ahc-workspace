// 114  蓄電島の潮車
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
using VI = vector<vector<int>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, T, C, H;
  cin >> n >> T >> C >> H;
  V d(T), a(n), power(T);
  VI g(n);
  for (int& x : d) cin >> x;
  for (auto& row : g) {
    int L;
    cin >> L;
    row.resize(L);
    for (int& x : row) cin >> x;
  }
  auto add = [&](int i, int sign) {
    const int L = g[i].size();
    int p = a[i] / 2, s = a[i] % 2 ? -1 : 1;
    for (int t = 0; t < T; t++) {
      power[t] += sign * g[i][p];
      p = (p + s + L) % L;
    }
  };
  auto loss = [&]() {
    int b = H;
    ll z = 0;
    for (int t = 0; t < T; t++) {
      int x = b + power[t] - d[t];
      if (x < 0)
        z += 8LL * x * x;
      else
        z += max(0, x - C);
      b = clamp(x, 0, C);
    }
    int lack = max(0, H - b);
    return z + lack * lack;
  };
  for (int i = 0; i < n; i++) add(i, 1);
  ll now = loss();
  BestKeeper<ll, V> best(now, a, false);
  mt19937 gen(114);
  SimulatedAnnealing sa(600, 0.5, 114);
  for (int t = 0; t < 32000; t++) {
    int i = gen() % n, old = a[i];
    add(i, -1);
    a[i] = gen() % (2 * g[i].size());
    add(i, 1);
    ll cand = loss();
    if (sa.accept(now - cand, t / 32000.0)) {
      now = cand;
      best.update(now, a);
    } else {
      add(i, -1);
      a[i] = old;
      add(i, 1);
    }
  }
  cout << best.best_score << '\n';
  for (int x : best.best_state) cout << x / 2 << " " << (x % 2 ? -1 : 1) << '\n';
}
