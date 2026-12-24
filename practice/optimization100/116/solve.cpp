// 116  風待ちモビール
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
using V = vector<int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n;
  cin >> n;
  V w(2 * n), h(2 * n), L(n), R(n), a(2 * n - 2);
  for (int i = 0; i < n; i++) cin >> w[i];
  for (int t = 0; t < n - 1; t++) cin >> L[t] >> R[t];
  iota(a.begin(), a.end(), 0);
  auto loss = [&]() {
    int z = 0;
    for (int t = 0; t < n - 1; t++) {
      int i = a[2 * t], j = a[2 * t + 1], d = h[i] - h[j];
      z += abs(w[i] * L[t] - w[j] * R[t]) + 4 * d * d;
      w[n + t] = w[i] + w[j];
      h[n + t] = max(h[i], h[j]) + 1;
    }
    return z;
  };
  int now = loss();
  BestKeeper<int, V> best(now, a, false);
  mt19937 gen(116);
  SimulatedAnnealing sa(210, 0.5, 116);
  for (int t = 0; t < 100000; t++) {
    int i = gen() % a.size(), j = gen() % a.size();
    if (a[i] >= n + j / 2 || a[j] >= n + i / 2) continue;
    swap(a[i], a[j]);
    int cand = loss();
    if (sa.accept(now - cand, t / 100000.0)) {
      now = cand;
      best.update(cand, a);
    } else
      swap(a[i], a[j]);
  }
  cout << best.best_score << '\n';
  for (int i = 0; i < n - 1; i++)
    cout << best.best_state[2 * i] << " " << best.best_state[2 * i + 1] << '\n';
}
