// 095  曲順で変わる拍手
#include "library/simple-beam-search.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;
using V = vector<int>;
using VI = vector<vector<int>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int T;
  cin >> T;
  V v(T);
  for (int& x : v) cin >> x;
  VI c(T, V(T));
  for (auto& u : c)
    for (int& x : u) cin >> x;
  struct State {
    ll score = 0;
    V history;
    int last = 0;
    unsigned used = 0;
  };
  auto run = [&](int width) {
    SimpleBeamSearch<State, ll> beam(State{}, width);
    for (int t = 0; t < T; t++) {
      auto next = [&](const State& s, auto emit) {
        for (int j = 0; j < T; j++)
          if (!(s.used >> j & 1U)) {
            State y = s;
            y.score += t ? c[s.last][j] : v[j];
            y.last = j;
            y.used |= 1U << j;
            y.history.push_back(j);
            emit(move(y));
          }
      };
      auto rank = [](const State& s) { return s.score; };
      beam.step_each_with_key(next, rank,
                              [](const State& s) { return s.used * 32 + s.last; });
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
