// 060  規格を統一できる区間
#include "library/sparse-table.hpp"
#include <algorithm>
#include <iostream>
#include <numeric>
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
  auto st = make_sparse_table(a, [](int x, int y) { return gcd(x, y); });
  int ans = 0;
  for (int i = 0; i < n; i++) {
    int l = i, r = n + 1;
    while (l + 1 < r) {
      int m = (l + r) / 2;
      if (st.query(i, m) > 1)
        l = m;
      else
        r = m;
    }
    ans = max(ans, l - i);
  }
  cout << ans << endl;
}
