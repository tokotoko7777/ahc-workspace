// 035  閉鎖できる高額駅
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
  int best = 0;
  for (int i = 0; i < n; i++) {
    int c;
    cin >> c;
    if (!g.is_articulation(i)) best = max(best, c);
  }
  cout << best << endl;
}
