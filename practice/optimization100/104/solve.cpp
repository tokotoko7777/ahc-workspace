// 104  二段取りできる倉庫クレーン
#include "library/simple-beam-search.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using VI = vector<vector<int>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);

  int n, m;
  cin >> n >> m;
  struct State {
    VI pile, ops;
    int cost = 0;
  };
  State init;
  init.pile.resize(m);
  for (auto& v : init.pile) {
    int h;
    cin >> h;
    v.resize(h);
    for (int& x : v) cin >> x;
  }
  // ① 1箱を取り出し切るところまでが1遷移。
  auto take = [&](const State& s, int u, int b, int k, int i, int j) {
    State z = s;
    auto& v = z.pile[u];
    auto move_top = [&](int count, int dest) {
      if (!count) return;
      auto& d = z.pile[dest];
      d.insert(d.end(), v.end() - count, v.end());
      v.resize(v.size() - count);
      z.cost += 5 + count * (1 + abs(dest - u));
    };
    move_top(k, i);
    move_top(b - k, j);
    v.pop_back();
    z.ops.push_back({k, i, j});
    return z;
  };
  auto run = [&](bool greedy) {
    SimpleBeamSearch<State, int> beam(init, greedy ? 1 : 12, false);
    for (int t = 0; t < n; t++) {
      auto next = [&](const State& s, auto emit) {
        for (int u = 0; u < m; u++) {
          auto& v = s.pile[u];
          auto it = find(v.begin(), v.end(), t);
          if (it == v.end()) continue;
          int b = v.end() - it - 1;
          if (!b)
            emit(take(s, u, 0, 0, -1, -1));
          else if (greedy)
            emit(take(s, u, b, b, (u + 1) % m, -1));
          else
            for (int i = 0; i < m; i++)
              if (i != u) {
                emit(take(s, u, b, b, i, -1));
                for (int k = 1; k < b && k <= 4; k++)
                  for (int j = 0; j < m; j++)
                    if (j != u) emit(take(s, u, b, k, i, j));
              }
          return;
        }
      };
      // ② 探索用の下駄。最後の層では必ず実費だけになる。
      auto rank = [&](const State& s) {
        int value = s.cost;
        for (auto& v : s.pile)
          for (int j = 0; j < int(v.size()); j++)
            if (v[j] <= t + 5) value += 2 * (int(v.size()) - 1 - j);
        return value;
      };
      beam.step_each(next, rank);
    }
    return beam.best();
  };
  auto a = run(false), b = run(true);
  if (b.cost < a.cost) a = move(b);
  cout << a.cost << endl;
  for (auto& v : a.ops) cout << v[0] << " " << v[1] << " " << v[2] << endl;
}
