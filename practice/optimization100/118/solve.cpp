// 118  交互に開く活字箱
#include "library/aho-corasick.hpp"
#include "library/simulated-annealing.hpp"
#include "library/best-keeper.hpp"
#include <algorithm>
#include <array>
#include <iostream>
#include <random>
#include <string>
#include <utility>
#include <vector>

using namespace std;
using V = vector<int>;
using VI = vector<vector<int>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int m, k;
  string s;
  cin >> m >> k >> s;
  int n = s.size();
  AhoCorasick<4> ac;
  V len(m), cost(m), box(m, -1);
  for (int j = 0; j < m; j++) {
    string word;
    cin >> word >> cost[j];
    V pat;
    for (char c : word) pat.push_back(c - 'A');
    len[j] = pat.size();
    ac.add(pat, j);
    if (j < 2 * k) box[j] = j / k;
  }
  ac.build();
  VI at(n);
  for (int i = 0, state = 0; i < n; i++) {
    state = ac.advance(state, s[i] - 'A');
    for (int j : ac.matches(state)) at[i + 1 - len[j]].push_back(j);
  }
  vector<array<int, 2>> dp(n + 1), last(n + 1);
  auto solve = [&]() {
    fill(dp.begin(), dp.end(), array<int, 2>{1000000, 1000000});
    dp[0][0] = 0;
    auto relax = [&](int to, int b, int val, int j) {
      if (val < dp[to][b]) {
        dp[to][b] = val;
        last[to][b] = j;
      }
    };
    for (int i = 0; i < n; i++) {
      for (int b = 0; b < 2; b++) relax(i + 1, b, dp[i][b] + 3, -1);
      for (int j : at[i])
        if (box[j] >= 0) {
          int b = box[j];
          relax(i + len[j], 1 - b, dp[i][b] + cost[j], j);
        }
    }
    return min(dp[n][0], dp[n][1]);
  };
  int now = solve();
  BestKeeper<int, V> best(now, box, false);
  mt19937 gen(118);
  SimulatedAnnealing sa(36, 0.2, 118);
  for (int t = 0; t < 9000; t++) {
    int i = gen() % m, j = gen() % m;
    if (box[i] == box[j]) continue;
    swap(box[i], box[j]);
    int val = solve();
    if (sa.accept(now - val, t / 9000.0)) {
      now = val;
      best.update(val, box);
    } else
      swap(box[i], box[j]);
  }
  box = best.best_state;
  cout << solve() << '\n';
  for (int b = 0; b < 2; b++) {
    for (int j = 0; j < m; j++)
      if (box[j] == b) cout << j << " ";
    cout << '\n';
  }
  V ops;
  for (int i = n, b = dp[n][1] < dp[n][0]; i > 0;) {
    int j = last[i][b];
    ops.push_back(j);
    if (j < 0)
      i--;
    else {
      i -= len[j];
      b ^= 1;
    }
  }
  reverse(ops.begin(), ops.end());
  cout << ops.size() << '\n';
  for (int x : ops) cout << x << " ";
  cout << '\n';
}
