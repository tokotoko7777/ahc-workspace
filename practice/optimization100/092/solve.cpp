// 092  電池で動く撮影台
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
  int n, k, T;
  cin >> n >> k >> T;
  VI w(T, V(n));
  for (auto& v : w)
    for (int& x : v) cin >> x;
  struct State {
    ll score = 0;
    V history;
    int p = 0, used = 0;
  };
  auto run = [&](int width) {
    SimpleBeamSearch<State, ll> beam(State{}, width);
    for (int t = 0; t < T; t++) {
      auto next = [&](const State& s, auto emit) {
        for (int d = -1; d <= 1; d++) {
          int p = s.p + d;
          if (p < 0 || p >= n || (d && s.used == k)) continue;
          State y = s;
          y.p = p;
          y.used = d ? s.used + 1 : max(0, s.used - 1);
          y.score += w[t][p];
          y.history.push_back(d);
          emit(move(y));
        }
      };
      auto rank = [](const State& s) { return s.score; };
      beam.step_each_with_key(next, rank, [](const State& s) { return s.p * 31 + s.used; });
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
