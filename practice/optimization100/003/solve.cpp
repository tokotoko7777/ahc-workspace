// 003  集荷してから配達
#include "library/ordered-pair-insertion.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;
using VL = vector<long long>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n;
  ll p, q;
  cin >> n >> p >> q;
  VL a(n);
  for (auto& v : a) cin >> v;
  auto d = [](ll a, ll b) { return abs(a - b); };
  auto z = best_ordered_pair_insertion(a, p, q, d);
  cout << z.delta << endl;
}
