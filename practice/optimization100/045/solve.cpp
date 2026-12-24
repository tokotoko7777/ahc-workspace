// 045  消火栓の候補を比較
#include "library/grid-flood64.hpp"
#include <algorithm>
#include <bit>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

using namespace std;
using PI = pair<int, int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int h, w, k;
  cin >> h >> w >> k;
  vector<uint64_t> a(h), seed(h);
  vector<PI> choices;
  for (int i = 0; i < h; i++) {
    string s;
    cin >> s;
    for (int j = 0; j < w; j++) {
      if (s[j] != '#') a[i] |= 1ULL << j;
      if (s[j] == 'H') choices.emplace_back(i, j);
    }
  }
  GridFlood64 f(h, w);
  int best = 0;
  for (auto [i, j] : choices) {
    seed[i] = 1ULL << j;
    int score = 0;
    for (auto v : f.run(a, seed, k)) score += popcount(v);
    best = max(best, score);
    seed[i] = 0;
  }
  cout << best << endl;
}
