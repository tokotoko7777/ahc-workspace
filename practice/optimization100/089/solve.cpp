// 089  揺れの小さい積み替え
#include "library/cumulative-sum.hpp"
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

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n;
  cin >> n;
  V a(n), x(n);
  for (int& v : a) cin >> v;
  iota(x.begin(), x.end(), 0);
  auto cost = [&](const V& v) {
    V b;
    for (int i : v) b.push_back(a[i]);
    CumulativeSum<int> s(b);
    int z = 0;
    for (int i = 1; i <= n; i++) z = max(z, abs(s.query(0, i)));
    return z;
  };
  ll cur = cost(x);
  BestKeeper<ll, V> best(cur, x, false);
  mt19937 gen(123);
  SimulatedAnnealing sa(20, 0.1, 456);
  constexpr int steps = 6000;
  for (int s = 0; s < steps; s++) {
    int a0 = gen() % n, b = gen() % n;
    if (a0 > b) swap(a0, b);
    V y = x;
    reverse(y.begin() + a0, y.begin() + b + 1);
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
