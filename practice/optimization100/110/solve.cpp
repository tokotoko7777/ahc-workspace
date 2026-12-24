// 110  交差する搬送ロボットの配車
#include "library/hungarian.hpp"
#include "library/graph-bfs.hpp"
#include "library/space-time-bfs.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <numeric>
#include <random>
#include <string>
#include <utility>
#include <vector>

using namespace std;
using V = vector<int>;
using VL = vector<long long>;
using VI = vector<vector<int>>;
using VV = vector<vector<long long>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);

  int h, w, k, T;
  cin >> h >> w >> k >> T;
  int n = h * w;
  string grid, row;
  for (int j = 0; j < h; j++) {
    cin >> row;
    grid += row;
  }
  V start(k), via(k), goal(k), due(k), pay(k);
  for (int i = 0; i < k; i++) cin >> start[i] >> via[i];
  for (int i = 0; i < k; i++) cin >> goal[i] >> due[i] >> pay[i];
  VI g(n);
  for (int u = 0; u < n; u++)
    if (grid[u] == '.')
      for (int v : {u - 1, u + 1, u - w, u + w})
        if (v >= 0 && v < n && grid[v] == '.' && abs(u / w - v / w) + abs(u % w - v % w) == 1)
          g[u].push_back(v);
  VI d;
  for (int v : via) d.push_back(graph_bfs(g, v).distance);
  SpaceTimeBfs bfs;
  mt19937 rng(110);
  int best = -1;
  VI result;
  V assigned;
  for (int pass = 0; pass < 24; pass++) {
    // ① 無衝突かどうかは後で判断。ダミーの列で見送りを許す。
    VV cost(2 * k, VL(2 * k));
    for (int i = 0; i < k; i++)
      for (int j = 0; j < k; j++) {
        int a = d[i][start[i]], b = d[i][goal[j]];
        cost[i][j] = a < 0 || b < 0 || a + b > due[j]
                         ? 10000
                         : 3 * (a + b) - pay[j] + (pass ? int(rng() % 50) : 0);
      }
    V match = hungarian_minimum_assignment(cost), order(k), id(k, -1), used(k), pending(n);
    iota(order.begin(), order.end(), 0);
    if (pass) shuffle(order.begin(), order.end(), rng);
    for (int v : start) pending[v] = 1;
    PathReservations table(n, T);
    VI plan(k);
    int total = 0;
    for (int i : order) {
      pending[start[i]] = 0;
      auto enter = [&](int v, int t) { return !pending[v] && table.free(v, t); };
      auto step = [&](int u, int v, int t) { return table.no_swap(u, v, t); };
      auto a = bfs.find(g, start[i], via[i], 0, T, enter, step);
      // ② 集荷できたなら仮割当を優先。経路を引き切るまで予約しない。
      if (!a.empty()) {
        int time = int(a.size()) - 1;
        V pref(k);
        iota(pref.begin(), pref.end(), 0);
        if (match[i] < k) swap(pref[0], pref[match[i]]);
        for (int j : pref)
          if (!used[j] && time < due[j]) {
            auto b = bfs.find(g, via[i], goal[j], time, due[j], enter, step, true,
                              table.goal_from(goal[j]));
            if (b.empty()) continue;
            a.insert(a.end(), b.begin() + 1, b.end());
            plan[i] = move(a);
            id[i] = j;
            used[j] = 1;
            total += pay[j] - 3 * (int(plan[i].size()) - 1);
            break;
          }
      }
      if (id[i] < 0) plan[i] = {start[i]};
      // ③ 納品後も時刻 T までその場所を占有する。
      bool ok = table.reserve(0, plan[i], true);
      if (!ok) return 1;
      int last = plan[i].back();
      plan[i].resize(T + 1, last);
    }
    if (total > best) {
      best = total;
      result = move(plan);
      assigned = move(id);
    }
  }
  cout << best << endl;
  for (int i = 0; i < k; i++) {
    cout << assigned[i];
    for (int v : result[i]) cout << " " << v;
    cout << endl;
  }
}
