// 029  途中で鍵を拾う迷路
#include "library/grid-bfs.hpp"
#include <algorithm>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

using namespace std;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int h, w;
  cin >> h >> w;
  vector<string> a(h);
  for (auto& s : a) cin >> s;
  auto u = grid_bfs(a, {0, 0});
  auto v = grid_bfs(a, {h - 1, w - 1});
  int ans = 2 * h * w;
  for (int i = 0; i < h; i++)
    for (int j = 0; j < w; j++)
      if (a[i][j] == 'K' && u.reachable({i, j}) && v.reachable({i, j}))
        ans = min(ans, u.distance[i][j] + v.distance[i][j]);
  cout << (ans == 2 * h * w ? -1 : ans) << endl;
}
