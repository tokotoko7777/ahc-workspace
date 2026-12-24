// 027  一晩だけ開くゲート
#include "library/space-time-bfs.hpp"
#include <algorithm>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

using namespace std;
using VI = vector<vector<int>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, m;
  cin >> n >> m;
  VI g(n);
  while (m--) {
    int u, v;
    cin >> u >> v;
    g[u].push_back(v);
  }
  int t;
  cin >> t;
  vector<string> a(t + 1);
  for (auto& s : a) cin >> s;
  SpaceTimeBfs bfs;
  auto p = bfs.find(
      g, 0, n - 1, 0, t, [&](int v, int h) { return a[h][v] == '1'; },
      [](int, int, int) { return true; });
  cout << int(p.size()) - 1 << endl;
}
