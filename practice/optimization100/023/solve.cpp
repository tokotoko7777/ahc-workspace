// 023  標識を反転する回数
#include "library/zero-one-bfs.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using PI = pair<int, int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, m;
  cin >> n >> m;
  vector<vector<PI>> g(n);
  while (m--) {
    int u, v;
    cin >> u >> v;
    g[u].push_back({v, 0});
    g[v].push_back({u, 1});
  }
  cout << zero_one_bfs(g, 0).distance.back() << endl;
}
