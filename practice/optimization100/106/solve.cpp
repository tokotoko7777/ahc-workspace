// 106  回転スタンプで色を合わせる
#include "library/simulated-annealing.hpp"
#include "library/best-keeper.hpp"
#include <algorithm>
#include <cmath>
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

  int n, m, k, p;
  cin >> n >> m >> k >> p;
  VI a(n, V(n)), target = a;
  for (auto* g : {&a, &target})
    for (auto& row : *g)
      for (int& v : row) cin >> v;
  VI stamp(4 * m, V(9));
  for (int i = 0; i < 4 * m; i += 4) {
    for (int& v : stamp[i]) cin >> v;
    for (int r = 1; r < 4; r++)
      for (int j = 0; j < 9; j++) stamp[i + r][j] = stamp[i + r - 1][(2 - j % 3) * 3 + j / 3];
  }
  struct Press {
    int id = -1, y = 0, x = 0;
  };
  auto loss = [&](int i, int j) {
    int d = abs(a[i][j] - target[i][j]);
    d = min(d, p - d);
    return d * d;
  };
  // ① 盤面を書き換えながら新−旧を返す。空き枠の費用はゼロ。
  auto apply = [&](Press q, int sign) {
    if (q.id < 0) return 0;
    int diff = sign * 7;
    for (int u = 0; u < 9; u++) {
      int i = q.y + u / 3, j = q.x + u % 3;
      diff -= loss(i, j);
      a[i][j] = (a[i][j] + sign * stamp[q.id][u] + p) % p;
      diff += loss(i, j);
    }
    return diff;
  };
  int cur = 0;
  for (int i = 0; i < n; i++)
    for (int j = 0; j < n; j++) cur += loss(i, j);
  vector<Press> x(k);
  BestKeeper<int, vector<Press>> best(cur, x, false);
  SimulatedAnnealing sa(p * p * 0.35, 0.3, 106);
  mt19937 rng(4);
  for (int s = 0; s < 40000; s++) {
    int i = rng() % k;
    Press old = x[i], q;
    if (rng() % 10) q = {int(rng() % (4 * m)), int(rng() % (n - 2)), int(rng() % (n - 2))};
    // ② 同じマスに触れるので順番を固定する。
    int d = apply(old, -1);
    d += apply(q, +1);
    if (sa.accept(-d, s / 40000.0)) {
      x[i] = q;
      cur += d;
      best.update(cur, x);
    } else {
      apply(q, -1);
      apply(old, +1);
    }
  }
  x = best.best_state;
  cout << best.best_score << endl
       << count_if(x.begin(), x.end(), [](Press v) { return v.id >= 0; }) << endl;
  for (auto q : x)
    if (q.id >= 0) cout << q.id / 4 << " " << q.id % 4 << " " << q.y << " " << q.x << endl;
}
