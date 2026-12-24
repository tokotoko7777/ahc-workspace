// 091  両端からの競り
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
  V v(T), m(T);
  for (int& x : v) cin >> x;
  for (int& x : m) cin >> x;
  struct State {
    ll score = 0;
    V history;
    int l = 0;
  };
  auto run = [&](int width) {
    SimpleBeamSearch<State, ll> beam(State{}, width);
    for (int t = 0; t < T; t++) {
      auto next = [&](const State& s, auto emit) {
        for (int d : {0, 1}) {
          State y = s;
          int j = d == 0 ? s.l : T - 1 - (t - s.l);
          y.l += d == 0;
          y.score += v[j] * m[t];
          y.history.push_back(d);
          emit(move(y));
        }
      };
      auto rank = [](const State& s) { return s.score; };
      beam.step_each_with_key(next, rank, [](const State& s) { return s.l; });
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
