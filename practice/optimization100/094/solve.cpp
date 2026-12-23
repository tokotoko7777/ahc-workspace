// 094  工房への再投資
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
  int T;
  cin >> T;
  V v(T), c(T);
  for (int i = 0; i < T; i++) cin >> v[i] >> c[i];
  struct State {
    ll score = 0;
    V history;
    int power = 1;
  };
  auto run = [&](int width) {
    SimpleBeamSearch<State, ll> beam(State{}, width);
    for (int t = 0; t < T; t++) {
      auto next = [&](const State& s, auto emit) {
        for (int d : {0, 1}) {
          if (d && s.score < c[t]) continue;
          State y = s;
          y.score += d ? -c[t] : s.power * v[t];
          y.power += d;
          y.history.push_back(d);
          emit(move(y));
        }
      };
      auto rank = [](const State& s) { return s.score; };
      beam.step_each_with_key(next, rank, [](const State& s) { return s.power; });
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
