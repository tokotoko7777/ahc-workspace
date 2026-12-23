// 056  印章を2度押せる長さ
#include "library/z-algorithm.hpp"
#include <algorithm>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

using namespace std;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  string s;
  cin >> s;
  int n = s.size();
  auto z = z_algorithm(s);
  int best = 0;
  for (int i = 1; i < n; i++) best = max(best, min(i, z[i]));
  cout << best << endl;
}
