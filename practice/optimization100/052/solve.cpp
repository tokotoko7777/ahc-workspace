// 052  展示列を指定順へ
#include "library/inversion-count.hpp"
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
  V pos(n);
  for (int i = 0; i < n; i++) {
    int x;
    cin >> x;
    pos[x] = i;
  }
  for (int& x : a) x = pos[x];
  cout << inversion_count(a) << endl;
}
