// 102  通信が途切れる鍵付き迷路
#include "library/graph-bfs.hpp"
#include "library/forward-backward-dp.hpp"
#include <algorithm>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;
using V = vector<int>;
using VI = vector<vector<int>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);

  int h, w, T;
  cin >> h >> w >> T;
  int n = h * w;
  string b, s;
  for (int i = 0; i < h; i++) {
    cin >> s;
    b += s;
  }
  int start = b.find('S'), key = b.find('K'), goal = b.find('G');
  VI next(n, V(4)), g(n);
  int dr[] = {-1, 0, 1, 0}, dc[] = {0, 1, 0, -1};
  for (int v = 0; v < n; v++)
    for (int a = 0; a < 4; a++) {
      int r = v / w + dr[a], c = v % w + dc[a], u = r * w + c;
      next[v][a] = r < 0 || r >= h || c < 0 || c >= w || b[u] == '#' ? v : u;
      if (next[v][a] != v) g[v].push_back(u);
    }
  // ① BFS は指令列の種にだけ使う。
  V path;
  auto add = [&](int u, int v) {
    auto p = graph_bfs(g, u).path_to(v);
    for (int j = 1; j < int(p.size()); j++) {
      auto& row = next[p[j - 1]];
      path.push_back(find(row.begin(), row.end(), p[j]) - row.begin());
    }
  };
  add(start, key);
  add(key, goal);
  // ② 状態は位置 + 鍵フラグ。成功して終了した分は消す。
  auto step = [&](int t, int id, int a, auto emit) {
    int v = next[id % n][a];
    bool have = id >= n || v == key;
    emit(id, 0.5, 0);
    if (have && v == goal)
      emit(-1, 0.5, T - t);
    else
      emit(v + have * n, 0.5, 0);
  };
  vector<double> init(2 * n);
  init[start] = 1;
  V best;
  double z = -1;
  for (int rep : {1, 2}) {
    V x;
    for (int a : path)
      for (int j = 0; j < rep; j++) x.push_back(a);
    x.resize(T, 0);
    ForwardBackwardDP<int> dp(2 * n);
    dp.build(init, x, step);
    for (int pass = 0; pass < 4; pass++)
      for (int j = 0; j < T; j++) {
        int t = pass % 2 ? T - 1 - j : j, winner = x[t];
        double val = dp.score();
        for (int d = 0; d < 4; d++) {
          double q = dp.score_if_changed(t, d, step);
          if (q > val) val = q, winner = d;
        }
        if (winner != x[t]) {
          x[t] = winner;
          dp.commit_change(t, winner, step);
        }
      }
    if (dp.score() > z) z = dp.score(), best = x;
  }
  cout << ll(z * (1LL << T)) << endl;
  for (int d : best) cout << d << " ";
  cout << endl;
}
