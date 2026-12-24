// 101  遅配と積載上限のある宅配便
#include "library/simulated-annealing.hpp"
#include "library/best-keeper.hpp"
#include "library/point-2d.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <random>
#include <utility>
#include <vector>

using namespace std;
using V = vector<int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);

  int n, k, cap;
  cin >> n >> k >> cap;
  vector<Point2D<int>> src(n), dst(n);
  V open(n), due(n), pay(n);
  for (int i = 0; i < n; i++)
    cin >> src[i].x >> src[i].y >> dst[i].x >> dst[i].y >> open[i] >> due[i] >> pay[i];
  // ① 得点。列の生成側が集荷先行と重複なしを保証する。
  auto eval = [&](const V& route) {
    int t = 0, z = 0, load = 0;
    Point2D<int> p{};
    for (int a : route) {
      int i = abs(a) - 1;
      auto q = a > 0 ? src[i] : dst[i];
      t += manhattan_distance(p, q);
      p = q;
      if (a > 0) {
        if (++load > cap) return -1000000000;
        t = max(t, open[i]);
      } else {
        --load;
        z += pay[i] - 4 * max(0, t - due[i]);
      }
    }
    return z - t - p.x - p.y;
  };
  V x;
  for (int i = 1; i <= k; i++) {
    x.push_back(i);
    x.push_back(-i);
  }
  int score = eval(x);
  BestKeeper<int, V> best(score, x);
  mt19937 rng(101);
  SimulatedAnnealing sa(300, 0.3, 1);
  for (int it = 0; it < 700; it++) {
    // ② 注文ごと抜く。元の注文を戻して順序だけ直すこともできる。
    int old = abs(x[rng() % x.size()]);
    V rest, free, used(n + 1);
    for (int a : x)
      if (abs(a) != old) {
        rest.push_back(a);
        used[abs(a)] = 1;
      }
    for (int j = 1; j <= n; j++)
      if (!used[j]) free.push_back(j);
    int pick = it % 3 == 0 ? old : free[rng() % free.size()];
    V y;
    int top = -1000000000;
    for (int l = 0; l <= int(rest.size()); l++) {
      V v = rest;
      v.insert(v.begin() + l, pick);
      for (int r = l + 1; r <= int(v.size()); r++) {
        v.insert(v.begin() + r, -pick);
        int z = eval(v);
        if (z > top) {
          top = z;
          y = v;
        }
        v.erase(v.begin() + r);
      }
    }
    if (sa.accept(top - score, it / 700.0)) {
      score = top;
      x = move(y);
      best.update(score, x);
    }
  }
  cout << best.best_score << endl;
  for (int a : best.best_state) cout << a << " ";
  cout << endl;
}
