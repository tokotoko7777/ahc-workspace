// 098  模様を織る
#include "library/simple-beam-search.hpp"
#include "library/aho-corasick.hpp"
#include <algorithm>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;
using V = vector<int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int T, k, m;
  cin >> T >> k >> m;
  AhoCorasick<2> ac;
  V w(m);
  for (int j = 0; j < m; j++) {
    string s;
    cin >> s >> w[j];
    V a;
    for (char c : s) a.push_back(c - '0');
    ac.add(a, j);
  }
  ac.build();
  struct State {
    ll score = 0;
    V history;
    int node = 0, ones = 0;
  };
  auto run = [&](int width) {
    SimpleBeamSearch<State, ll> beam(State{}, width);
    for (int t = 0; t < T; t++) {
      auto next = [&](const State& s, auto emit) {
        for (int d : {0, 1})
          if (s.ones + d <= k) {
            State y = s;
            y.ones += d;
            y.node = ac.advance(s.node, d);
            for (int j : ac.matches(y.node)) y.score += w[j];
            y.history.push_back(d);
            emit(move(y));
          }
      };
      auto rank = [](const State& s) { return s.score; };
      beam.step_each_with_key(next, rank,
                              [](const State& s) { return s.node * 101 + s.ones; });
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
