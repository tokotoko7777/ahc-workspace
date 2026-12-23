// 087  並列機械の残業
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

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, k;
  cin >> n >> k;
  V a(n), x(n), load(k);
  for (int i = 0; i < n; i++) {
    cin >> a[i];
    x[i] = i % k;
    load[x[i]] += a[i];
  }
  auto cost = [&]() { return *max_element(load.begin(), load.end()); };
  ll cur = cost();
  BestKeeper<ll, V> best(cur, x, false);
  mt19937 gen(123);
  SimulatedAnnealing sa(12, 0.1, 456);
  constexpr int steps = 6000;
  for (int s = 0; s < steps; s++) {
    int j = gen() % n, b = gen() % k, a0 = x[j];
    load[a0] -= a[j];
    load[b] += a[j];
    ll delta = cost() - cur;
    load[b] -= a[j];
    load[a0] += a[j];
    // delta は新しい値 − 現在値。accept には改善幅を渡す。
    if (sa.accept(-delta, double(s) / steps)) {
      load[a0] -= a[j];
      load[b] += a[j];
      x[j] = b;
      cur += delta;
      best.update(cur, x);
    }
  }
  cout << best.best_score << endl;
  for (int v : best.best_state) cout << v << " ";
  cout << endl;
}
