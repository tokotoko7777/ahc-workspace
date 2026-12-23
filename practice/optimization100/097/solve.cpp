// 097  回転盤を止める時刻
#include "library/simple-beam-search.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;
using V = vector<int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, k, T;
  cin >> n >> k >> T;
  V target(T);
  for (int& v : target) cin >> v;
  struct State {
    ll score = 0;
    V history;
    int pos = 0, v = 0;
  };
  auto run = [&](int width) {
    SimpleBeamSearch<State, ll> beam(State{}, width);
    for (int t = 0; t < T; t++) {
      auto next = [&](const State& s, auto emit) {
        for (int d : {-1, 0, 1}) {
          int v = s.v + d;
          if (abs(v) > k) continue;
          State y = s;
          y.v = v;
          y.pos = ((s.pos + v) % n + n) % n;
          int dist = abs(y.pos - target[t]);
          y.score -= min(dist, n - dist);
          y.history.push_back(d);
          emit(move(y));
        }
      };
      auto rank = [](const State& s) { return s.score; };
      beam.step_each_with_key(next, rank,
                              [](const State& s) { return s.pos * 41 + s.v + 20; });
    }
    return beam.best();
  };
  // 幅1の貪欲解も完成まで作り、最終値で選ぶ。
  State ans = run(1), wide = run(64);
  if (wide.score > ans.score) ans = move(wide);
  cout << -ans.score << endl;
  for (int v : ans.history) cout << v << " ";
  cout << endl;
}
