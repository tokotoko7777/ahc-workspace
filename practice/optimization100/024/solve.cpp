// 024  避難所の最悪距離
#include "library/multi-source-bfs.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using V = vector<int>;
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
    g[v].push_back(u);
  }
  int k;
  cin >> k;
  V s(k);
  for (int& x : s) cin >> x;
  auto d = multi_source_bfs(g, s).distance;
  cout << (count(d.begin(), d.end(), -1) ? -1 : *max_element(d.begin(), d.end())) << endl;
}
