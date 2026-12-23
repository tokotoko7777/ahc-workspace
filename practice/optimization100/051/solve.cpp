// 051  高度記録の打ち切り
#include "library/longest-increasing-subsequence.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using V = vector<int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n;
  cin >> n;
  V a(n);
  for (int& x : a) cin >> x;
  cout << n - longest_increasing_subsequence(a, true).length() << endl;
}
