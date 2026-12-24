// 099  畑ごとの休耕日
#include "library/simple-beam-search.hpp"
#include <algorithm>
#include <array>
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
  int n, T;
  cin >> n >> T;
  V d(n);
  for (int& v : d) cin >> v;
  VI w(T, V(n));
  for (auto& v : w)
    for (int& x : v) cin >> x;
  struct State {
    ll score = 0;
    V history;
    array<int, 10> wait{};
    ll key = 0;
  };
  auto run = [&](int width) {
    SimpleBeamSearch<State, ll> beam(State{}, width);
    for (int t = 0; t < T; t++) {
      auto next = [&](const State& s, auto emit) {
        for (int i = -1; i < n; i++) {
          if (i >= 0 && s.wait[i]) continue;
          State y = s;
          y.key = 0;
          for (int j = 0; j < n; j++) {
            y.wait[j] = i == j ? d[j] : max(0, s.wait[j] - 1);
            y.key = y.key * 10 + y.wait[j];
          }
          if (i >= 0) y.score += w[t][i];
          y.history.push_back(i);
          emit(move(y));
        }
      };
      auto rank = [](const State& s) { return s.score; };
      beam.step_each_with_key(next, rank, [](const State& s) { return s.key; });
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
