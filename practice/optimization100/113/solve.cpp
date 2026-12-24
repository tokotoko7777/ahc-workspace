// 113  化石標本の鑑定台
#include "library/top-k.hpp"
#include "library/best-keeper.hpp"
#include <algorithm>
#include <iostream>
#include <numeric>
#include <random>
#include <string>
#include <utility>
#include <vector>

using namespace std;
using V = vector<int>;
using PI = pair<int, int>;
using VI = vector<vector<int>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, m, C, D, B;
  cin >> n >> m >> C >> D >> B;
  V price(m), kind(n), w(n);
  vector<string> x(n);
  for (auto& v : price) cin >> v;
  for (int i = 0; i < n; i++) cin >> kind[i] >> w[i] >> x[i];
  auto cost = [&](const V& ids) {
    V a(C);
    int s = 0;
    for (int i : ids) {
      a[kind[i]] += w[i];
      s += w[i];
    }
    return 10 * (s - *max_element(a.begin(), a.end()));
  };
  int L = (1 << D) - 1;
  V all(n);
  iota(all.begin(), all.end(), 0);
  BestKeeper<int, V> best(cost(all), V(L, -1), false);
  mt19937 gen(113);
  for (int run = 0; run < 32; run++) {
    int total = cost(all);
    V tree(L, -1);
    VI leaf(2 * L + 1);
    leaf[0] = all;
    for (int t = 0; t < B; t++) {
      TopK<int, PI> pick(5);
      for (int v = 0; v < L; v++)
        if (leaf[v].size() > 1) {
          int old = cost(leaf[v]);
          for (int j = 0; j < m; j++) {
            V part[2];
            for (int i : leaf[v]) part[x[i][j] - '0'].push_back(i);
            if (part[0].empty() || part[1].empty()) continue;
            int gain = old - cost(part[0]) - cost(part[1]) - int(leaf[v].size()) * price[j];
            pick.add(gain, {v, j});
          }
        }
      if (!pick.size()) break;
      auto [gain, node] = pick.entries[(run && gen() % 3 == 0) ? gen() % pick.size() : 0];
      auto [v, j] = node;
      tree[v] = j;
      for (int i : leaf[v]) leaf[2 * v + 1 + (x[i][j] - '0')].push_back(i);
      leaf[v].clear();
      total -= gain;
      best.update(total, tree);
    }
  }
  cout << best.best_score << '\n';
  for (int j : best.best_state) cout << j << " ";
  cout << '\n';
}
