// 011  空いた席に誰を戻すか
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
  int n;
  cin >> n;
  VV c(n, VL(n));
  for (auto& row : c)
    for (auto& x : row) cin >> x;
  auto p = hungarian_minimum_assignment(c);
  ll total = 0;
  for (int i = 0; i < n; i++) total += c[i][p[i]];
  cout << total << endl;
  for (int i = 0; i < n; i++) cout << p[i] << (i + 1 == n ? '\n' : ' ');
}
