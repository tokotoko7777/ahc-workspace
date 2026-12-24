// 018  断ってもよい案件
#include "library/hungarian.hpp"
#include <algorithm>
#include <iostream>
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
  VV w(n + m, VL(n + m));
  for (int i = 0; i < n; i++)
    for (int j = 0; j < m; j++) {
      cin >> w[i][j];
      w[i][j] *= -1;
    }
  auto col = hungarian_minimum_assignment(w);
  ll ans = 0;
  for (int i = 0; i < n; i++) ans -= w[i][col[i]];
  cout << ans << endl;
}
