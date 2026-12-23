// 012  最後の救援車の到着
#include "library/binary-search-answer.hpp"
#include "library/bipartite-matching.hpp"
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
  auto ok = [&](int t) {
    BipartiteMatching g(n, n);
    for (int i = 0; i < n; i++)
      for (int j = 0; j < n; j++)
        if (c[i][j] <= t) g.add_edge(i, j);
    return g.solve().size() == n;
  };
  cout << binary_search_first_true(-1, 1000000, ok) << endl;
}
