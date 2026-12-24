// 111  二色の影絵工房
#include "library/simulated-annealing.hpp"
#include "library/best-keeper.hpp"
#include <algorithm>
#include <iostream>
#include <numeric>
#include <random>
#include <utility>
#include <vector>

using namespace std;
using V = vector<int>;
using VI = vector<vector<int>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n;
  cin >> n;
  VI w(n, V(2));
  for (auto& row : w) cin >> row[0] >> row[1];
  VI err(2, V(2 * n - 1));
  int loss = 0;
  for (auto& row : err)
    for (int& r : row) {
      cin >> r;
      r = -r;
      loss += r * r;
    }
  V pos(n), flip(n);
  iota(pos.begin(), pos.end(), 0);
  auto shift = [&](int& r, int d) {
    loss += d * (2 * r + d);
    r += d;
  };
  auto light = [&](int i, int s) {
    shift(err[0][i + pos[i]], s * w[i][flip[i]]);
    shift(err[1][i - pos[i] + n - 1], s * w[i][1 - flip[i]]);
  };
  for (int i = 0; i < n; ++i) light(i, 1);
  auto move = [&](int i, int j) {
    light(i, -1);
    if (i != j) light(j, -1);
    if (i == j)
      flip[i] ^= 1;
    else
      swap(pos[i], pos[j]);
    light(i, 1);
    if (i != j) light(j, 1);
  };
  BestKeeper<int, pair<V, V>> best(loss, {pos, flip}, false);
  SimulatedAnnealing sa(110, 0.3, 111);
  mt19937 gen(111);
  for (int t = 0; t < 120000; t++) {
    int i = gen() % n, j = gen() % 4 ? int(gen() % n) : i, old = loss;
    move(i, j);
    if (!sa.accept(old - loss, t / 120000.0)) move(i, j);
    if (loss < best.best_score) best.update(loss, {pos, flip});
  }
  auto& [a, b] = best.best_state;
  cout << best.best_score << '\n';
  for (int i = 0; i < n; i++) cout << a[i] << " " << b[i] << '\n';
}
