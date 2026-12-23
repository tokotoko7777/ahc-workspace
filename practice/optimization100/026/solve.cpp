// 026  診療所を1か所建てる
#include "library/floyd-warshall.hpp"
#include <algorithm>
#include <iostream>
#include <numeric>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;
using VL = vector<long long>;
using VV = vector<vector<long long>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, m;
  cin >> n >> m;
  ll inf = 1LL << 55;
  VV d(n, VL(n, inf));
  for (int i = 0; i < n; i++) d[i][i] = 0;
  while (m--) {
    int u, v;
    ll w;
    cin >> u >> v >> w;
    d[u][v] = d[v][u] = min(w, d[u][v]);
  }
  floyd_warshall(d, inf);
  ll ans = inf;
  for (auto& r : d) ans = min(ans, accumulate(r.begin(), r.end(), 0LL));
  cout << ans << endl;
}
