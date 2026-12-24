// 120  鉱物館の封印入札
#include "library/simulated-annealing.hpp"
#include "library/best-keeper.hpp"
#include <algorithm>
#include <array>
#include <iostream>
#include <random>
#include <utility>
#include <vector>

using namespace std;
using V = vector<int>;
using VI = vector<vector<int>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, S, m, B;
  cin >> n >> S >> m >> B;
  V v(n), a(n);
  for (int& x : v) cin >> x;
  VI p(S, V(n));
  for (auto& row : p)
    for (int& x : row) cin >> x;
  vector<array<int, 4>> show(m);
  for (auto& row : show)
    for (int& x : row) cin >> x;
  auto score = [&]() {
    int worst = 1000000000, total = 0;
    for (auto& row : p) {
      int z = 0;
      auto win = [&](int j) { return a[j] >= row[j]; };
      for (int i = 0; i < n; i++)
        if (win(i)) z += v[i] - a[i];
      for (auto [i, j, k, w] : show)
        if (win(i) && win(j) && win(k)) z += w;
      total += z;
      worst = min(worst, z);
    }
    return total + S * worst;
  };
  BestKeeper<int, V> best(0, a);
  SimulatedAnnealing sa(45 * S, 0.1, 120);
  mt19937 gen(120);
  auto draw = [&](int i) { return gen() % 4 ? p[gen() % S][i] : 0; };
  int now = 0, spent = 0;
  for (int t = 0; t < 24000; t++) {
    int i = gen() % n, j = gen() % n;
    if (i == j) continue;
    int u = a[i], v0 = a[j];
    a[i] = draw(i);
    if (gen() % 2) a[j] = draw(j);
    int cost = spent + a[i] + a[j] - u - v0;
    if (cost <= B) {
      int z = score();
      if (sa.accept(z - now, t / 24000.0)) {
        now = z;
        spent = cost;
        best.update(z, a);
        continue;
      }
    }
    a[i] = u;
    a[j] = v0;
  }
  cout << best.best_score << '\n';
  for (int x : best.best_state) cout << x << " ";
  cout << '\n';
}
