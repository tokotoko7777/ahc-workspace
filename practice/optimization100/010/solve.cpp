// 010  入場料つきスタンプラリー
#include "library/route-utils.hpp"
#include "library/best-keeper.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <numeric>
#include <utility>
#include <vector>

using namespace std;
using V = vector<int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, b;
  cin >> n >> b;
  V x(n + 1), y(n + 1), fee(n), score(n), p(n);
  for (int i = 0; i < n; i++) cin >> x[i] >> y[i] >> fee[i] >> score[i];
  iota(p.begin(), p.end(), 0);
  auto d = [&](int i, int j) { return abs(x[i] - x[j]) + abs(y[i] - y[j]); };
  BestKeeper<int, V> best(0, {});
  do {
    V path{n};
    int points = 0, pay = 0;
    for (int u : p) {
      path.push_back(u);
      pay += fee[u];
      points += score[u];
      if (route_length(path, d) + d(u, n) + pay <= b) best.update(points, path);
    }
  } while (next_permutation(p.begin(), p.end()));
  cout << best.best_score << endl;
}
