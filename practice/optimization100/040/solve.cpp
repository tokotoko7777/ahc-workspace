// 040  ループ前の観光
#include "library/functional-graph.hpp"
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
  FunctionalGraph g(a);
  int best = 0;
  for (int i = 0; i < n; i++) best = max(best, g.steps_to_cycle[i] + g.cycle_length(i));
  cout << best << endl;
}
