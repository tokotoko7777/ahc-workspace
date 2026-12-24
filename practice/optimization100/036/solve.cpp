// 036  道路を1本だけ交換
#include "library/lowlink.hpp"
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
  vector<PI> e(m);
  for (auto& [u, v] : e) cin >> u >> v;
  Lowlink g(n, e);
  int q, best = 0;
  cin >> q;
  while (q--) {
    int id, a, b, v;
    cin >> id >> a >> b >> v;
    if (g.connected_after_exchange(id, a, b)) best = max(best, v);
  }
  cout << best << endl;
}
