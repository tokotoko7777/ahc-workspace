// 034  片道で終える点検車
#include "library/tree-diameter.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n;
  cin >> n;
  vector<vector<pair<int, ll>>> g(n);
  ll sum = 0;
  for (int i = 1; i < n; i++) {
    int a, b, w;
    cin >> a >> b >> w;
    g[a].push_back({b, w});
    g[b].push_back({a, w});
    sum += w;
  }
  cout << 2 * sum - tree_diameter(g).length << endl;
}
