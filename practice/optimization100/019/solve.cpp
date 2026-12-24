// 019  電波塔の離隔
#include "library/binary-search-answer.hpp"
#include "library/two-sat.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using V = vector<int>;
using VI = vector<vector<int>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n;
  cin >> n;
  VI a(n, V(2));
  for (auto& r : a) cin >> r[0] >> r[1];
  auto ok = [&](int d) {
    TwoSat s(n);
    for (int i = 0; i < n; i++)
      for (int j = 0; j < i; j++)
        for (int x = 0; x < 2; x++)
          for (int y = 0; y < 2; y++)
            if (abs(a[i][x] - a[j][y]) < d) s.add_clause(i, !x, j, !y);
    return s.solve();
  };
  cout << binary_search_last_true(0, 1000001, ok) << endl;
}
