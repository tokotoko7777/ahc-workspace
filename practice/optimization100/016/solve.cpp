// 016  展示の同時配置禁止
#include "library/conflict-assignment.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using VL = vector<long long>;
using VV = vector<vector<long long>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n;
  cin >> n;
  VV c(n, VL(n));
  for (auto& row : c)
    for (auto& x : row) cin >> x;
  ConflictAssignment a(n, n);
  for (int i = 0; i < n; i++)
    for (int j = 0; j < n; j++) a.allow(i, j, c[i][j]);
  int f;
  cin >> f;
  while (f--) {
    int i, x, j, y;
    cin >> i >> x >> j >> y;
    a.forbid_pair(i, x, j, y);
  }
  cout << a.solve().cost.value_or(-1) << endl;
}
