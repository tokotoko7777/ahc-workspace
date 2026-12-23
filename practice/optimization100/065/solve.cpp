// 065  直線上の中継局
#include "library/binary-search-answer.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using V = vector<int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, k;
  cin >> n >> k;
  V x(n);
  for (int& v : x) cin >> v;
  sort(x.begin(), x.end());
  auto ok = [&](int d) {
    int last = x[0], cnt = 1;
    for (int i = 1; i < n; i++)
      if (x[i] - last >= d) {
        last = x[i];
        ++cnt;
      }
    return cnt >= k;
  };
  cout << binary_search_last_true(0, 1000000001, ok) << endl;
}
