// 014  夜勤の外注費
#include "library/min-cost-flow.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, m;
  cin >> n >> m;
  int s = n + m, t = s + 1;
  MinCostFlow<int, ll> g(t + 1);
  for (int j = 0; j < m; ++j) {
    int b;
    cin >> b;
    g.add_edge(n + j, t, b, 0);
  }
  for (int i = 0; i < n; i++) {
    g.add_edge(s, i, 1, 0);
    for (int j = 0; j < m; j++) {
      int c;
      cin >> c;
      g.add_edge(i, n + j, 1, c);
    }
  }
  auto [sent, cost] = g.flow(s, t, n);
  cout << (sent == n ? cost : -1) << endl;
}
