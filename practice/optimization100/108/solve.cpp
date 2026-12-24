// 108  壊れ物を守るスライド仕分け
#include "library/simple-beam-search.hpp"
#include "library/best-keeper.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

using namespace std;
using V = vector<int>;
using VI = vector<vector<int>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);

  int n, T;
  cin >> n >> T;
  string grid, row;
  for (int j = 0; j < n; j++) {
    cin >> row;
    grid += row;
  }
  struct State {
    string board;
    V ops;
    int score = 0, prev = -1;
  };
  State start{grid, {}};
  BestKeeper<int, V> best(0, {});
  SimpleBeamSearch<State, int> beam(start, 26);
  VI cells(4 * n);
  for (int d = 0; d < 4; d++)
    for (int i = 0; i < n; i++)
      for (int j = 0; j < n; j++) {
        int k = d % 2 ? n - 1 - j : j;
        cells[d * n + i].push_back(d < 2 ? i * n + k : k * n + i);
      }
  auto next = [&](const State& s, auto emit) {
    for (int a = 0; a < 4 * n; a++) {
      auto& v = cells[a];
      char c = s.board[v[0]];
      if (c == '#') continue;
      State y = s;
      y.score -= 5;
      if (s.prev >= 0) y.score -= 8 * (a / n != s.prev / n) + abs(a % n - s.prev % n);
      if (c != '.') y.score += 100 * (c - '0');
      for (int j = 1; j < n; j++) y.board[v[j - 1]] = s.board[v[j]];
      y.board[v.back()] = '.';
      y.prev = a;
      y.ops.push_back(a);
      emit(move(y));
    }
  };
  // ① これは選抜用。実際の出力では加算しない。
  auto rank = [&](const State& s) {
    int z = s.score;
    for (int i = 0; i < n * n; i++)
      if (s.board[i] >= '1') {
        int r = i / n, c = i % n, depth = min({r, c, n - 1 - r, n - 1 - c});
        z += (s.board[i] - '0') * max(0, 24 - 7 * depth);
      }
    return z;
  };
  auto key = [](const State& s) { return s.board + char(s.prev); };
  // ② 幅から漏れる状態も、操作をここでやめる候補になる。
  auto save = [&](const State& s, int) { best.update(s.score, s.ops); };
  for (int t = 0; t < T; t++)
    if (!beam.step_each_with_key_and_observe(next, rank, key, save)) break;
  cout << best.best_score << endl << best.best_state.size() << endl;
  for (int a : best.best_state) cout << a / n << " " << a % n << endl;
}
