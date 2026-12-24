// 020  合流する給水網
#include "library/max-flow.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, m;
  cin >> n >> m;
  MaxFlow<ll> f(n);
  while (m--) {
    int u, v, c;
    cin >> u >> v >> c;
    f.add_edge(u, v, c);
  }
  cout << f.flow(0, n - 1) << endl;
}
