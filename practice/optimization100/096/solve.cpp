// 096  棚をまたぐ箱
#include "library/simple-beam-search.hpp"
#include <algorithm>
#include <array>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;
using V = vector<int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int w, T;
  cin >> w >> T;
  V a(T), h(T);
  for (int i = 0; i < T; i++) cin >> a[i] >> h[i];
  struct State {
    ll score = 0;
    V history;
    array<int, 12> col{};
  };
  auto run = [&](int width) {
    SimpleBeamSearch<State, ll> beam(State{}, width);
    for (int t = 0; t < T; t++) {
      auto next = [&](const State& s, auto emit) {
        for (int j = 0; j + a[t] <= w; j++) {
          State y = s;
          auto l = y.col.begin() + j, r = l + a[t];
          int z = *max_element(l, r) + h[t];
          fill(l, r, z);
          y.score = min(s.score, -ll(z));
          y.history.push_back(j);
          emit(move(y));
        }
      };
      auto rank = [](const State& s) { return s.score; };
      beam.step_each(next, rank);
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
