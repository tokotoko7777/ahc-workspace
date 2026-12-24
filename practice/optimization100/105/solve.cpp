// 105  重複キーのある速記盤
#include "library/sequence-overlap.hpp"
#include "library/simulated-annealing.hpp"
#include "library/best-keeper.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <numeric>
#include <random>
#include <string>
#include <utility>
#include <vector>

using namespace std;
using V = vector<int>;
using VI = vector<vector<int>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);

  int h, w, n, l;
  cin >> h >> w >> n >> l;
  string b, s;
  for (int i = 0; i < h; i++) {
    cin >> s;
    b += s;
  }
  V cost(h * w);
  VI pos(26);
  for (int i = 0; i < h * w; i++) {
    cin >> cost[i];
    pos[b[i] - 'A'].push_back(i);
  }
  vector<string> words(n);
  for (auto& v : words) cin >> v;
  // ① 訪問順から打つ文字を作る。
  auto join = [&](const V& p) {
    string text;
    for (int j : p) {
      int k = suffix_prefix_overlap(text, words[j]);
      text.append(words[j], k, string::npos);
    }
    return text;
  };
  auto dist = [&](int i, int j) { return abs(i / w - j / w) + abs(i % w - j % w); };
  // ② 文字列が決まった後の場所選びは厳密に解く。
  auto type = [&](const string& text, V* result = nullptr) {
    VI parent;
    if (result) parent.resize(text.size());
    V layer{0}, dp{0};
    for (int i = 0; i < int(text.size()); i++) {
      const V& next = pos[text[i] - 'A'];
      V nd;
      for (int v : next) {
        int best = 1000000000, who = -1;
        for (int j = 0; j < int(layer.size()); j++) {
          int d = dp[j] + dist(layer[j], v) + cost[v];
          if (d < best) best = d, who = j;
        }
        nd.push_back(best);
        if (result) parent[i].push_back(who);
      }
      layer = next;
      dp = move(nd);
    }
    int j = min_element(dp.begin(), dp.end()) - dp.begin();
    int total = dp[j];
    if (result) {
      result->resize(text.size());
      for (int i = int(text.size()) - 1; i >= 0; i--) {
        (*result)[i] = pos[text[i] - 'A'][j];
        j = parent[i][j];
      }
    }
    return total;
  };
  V x(n);
  iota(x.begin(), x.end(), 0);
  int cur = type(join(x));
  BestKeeper<int, V> best(cur, x, false);
  mt19937 rng(105);
  SimulatedAnnealing sa(25, 0.2, 22);
  for (int it = 0; it < 900; it++) {
    int a = rng() % n, d = rng() % n;
    swap(x[a], x[d]);
    int z = type(join(x));
    if (sa.accept(cur - z, it / 900.0)) {
      cur = z;
      best.update(cur, x);
    } else
      swap(x[a], x[d]);
  }
  V path;
  int score = type(join(best.best_state), &path);
  cout << score << endl << path.size() << endl;
  for (int v : path) cout << v << " ";
  cout << endl;
}
