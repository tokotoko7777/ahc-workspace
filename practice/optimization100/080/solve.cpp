// 080  一文字だけ直す操作列
#include "library/forward-backward-dp.hpp"
#include <algorithm>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, t;
  cin >> n >> t;
  vector<double> start(n + 1), v(n + 1);
  start[0] = 1;
  for (auto& x : v) cin >> x;
  string s;
  cin >> s;
  auto step = [&](int, int x, char a, auto emit) {
    emit(x, 0.5, 0);
    emit(clamp(x + (a == 'R' ? 1 : -1), 0, n), 0.5, 0);
  };
  ForwardBackwardDP<char> dp(n + 1);
  dp.build(start, vector<char>(s.begin(), s.end()), step, v);
  double best = dp.score_if_changed(0, s[0], step);
  for (int j = 0; j < t; j++)
    best = max(best, dp.score_if_changed(j, s[j] == 'R' ? 'L' : 'R', step));
  cout << ll(best * (1LL << t)) << endl;
}
