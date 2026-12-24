// 093  拾った宝石は一度だけ
#include "library/simple-beam-search.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;
using V = vector<int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int h, w, T;
  cin >> h >> w >> T;
  V a(h * w);
  for (int& v : a) cin >> v;
  struct State {
    ll score = 0;
    V history;
    int p = 0;
    unsigned long long seen = 1;
  };
  auto run = [&](int width) {
    SimpleBeamSearch<State, ll> beam(State{}, width);
    for (int t = 0; t < T; t++) {
      auto next = [&](const State& s, auto emit) {
        int dr[] = {0, -1, 0, 1, 0}, dc[] = {0, 0, 1, 0, -1};
        for (int d = 0; d < 5; d++) {
          int r = s.p / w + dr[d], c = s.p % w + dc[d];
          if (r < 0 || c < 0 || r >= h || c >= w) continue;
          State y = s;
          y.p = r * w + c;
          auto bit = 1ULL << y.p;
          if (!(s.seen & bit)) y.score += a[y.p];
          y.seen |= bit;
          y.history.push_back(d);
          emit(move(y));
        }
      };
      auto rank = [](const State& s) { return s.score; };
      beam.step_each_with_key(next, rank, [](const State& s) { return (s.seen << 6) | s.p; });
    }
    return beam.best();
  };
  // 幅1の貪欲解も完成まで作り、最終値で選ぶ。
  State ans = run(1), wide = run(64);
  if (wide.score > ans.score) ans = move(wide);
  cout << ans.score << endl;
  for (int v : ans.history) cout << v << " ";
  cout << endl;
}
