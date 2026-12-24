// 017  貸し出す撮影機材
#include "library/bipartite-matching.hpp"
#include <algorithm>
#include <cmath>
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
  V a(n), b(n), x(n);
  for (int i = 0; i < n; i++) cin >> a[i] >> b[i] >> x[i];
  BipartiteMatching g(n, n);
  for (int i = 0; i < n; i++)
    for (int j = 0; j < n; j++)
      if (b[i] + abs(x[i] - x[j]) <= a[j]) g.add_edge(i, j);
  cout << n - g.solve().size() << endl;
}
