// 085  巡回販売の拠点選び
#include "library/point-2d.hpp"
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
  int n, k;
  cin >> n >> k;
  vector<Point2D<int>> p(n);
  for (auto& v : p) cin >> v.x >> v.y;
  V x(k);
  iota(x.begin(), x.end(), 0);
  auto score = [&](const V& v) {
    ll z = 0;
    for (auto a : p) {
      int d = 1000;
      for (int j : v) d = min(d, manhattan_distance(a, p[j]));
      z += d;
    }
    return z;
  };
  ll cur = score(x);
  BestKeeper<ll, V> best(cur, x, false);
  mt19937 gen(123);
  SimulatedAnnealing sa(60, 0.1, 456);
  constexpr int steps = 6000;
  for (int s = 0; s < steps; s++) {
    int a = gen() % k, b = gen() % n;
    if (find(x.begin(), x.end(), b) != x.end()) continue;
    V y = x;
    y[a] = b;
    ll delta = score(y) - cur;
    // delta は新しい値 − 現在値。accept には改善幅を渡す。
    if (sa.accept(-delta, double(s) / steps)) {
      x = y;
      cur += delta;
      best.update(cur, x);
    }
  }
  cout << best.best_score << endl;
  for (int v : best.best_state) cout << v << " ";
  cout << endl;
}
