// 013  出店できない屋台
#include "library/bipartite-matching.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, m, e;
  cin >> n >> m >> e;
  BipartiteMatching g(n, m);
  while (e--) {
    int u, v;
    cin >> u >> v;
    g.add_edge(u, v);
  }
  cout << n - g.solve().size() << endl;
}
