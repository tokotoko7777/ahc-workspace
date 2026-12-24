// 103  隣接関係を残す学区再編
#include "library/grid-flood64.hpp"
#include "library/simulated-annealing.hpp"
#include "library/best-keeper.hpp"
#include <algorithm>
#include <iostream>
#include <random>
#include <utility>
#include <vector>

using namespace std;
using V = vector<int>;
using VI = vector<vector<int>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);

  int h, w, k;
  cin >> h >> w >> k;
  int n = h * w;
  V x(n), want(n), value(n);
  for (V* a : {&x, &want, &value})
    for (int& v : *a) cin >> v;
  using Rows = vector<uint64_t>;
  vector<Rows> mask(k, Rows(h));
  VI adj(n), seams(k, V(k));
  auto bit = [&](int p) { return uint64_t(1) << (p % w); };
  auto touch = [&](int a, int b, int d) {
    if (a != b) {
      seams[a][b] += d;
      seams[b][a] += d;
    }
  };
  int score = 0;
  for (int i = 0; i < n; i++) {
    mask[x[i]][i / w] |= bit(i);
    score += value[i] * (want[i] == x[i]);
    for (int j : {i - w, i - 1})
      if (j >= 0 && (j == i - w || i % w)) {
        adj[i].push_back(j);
        adj[j].push_back(i);
        touch(x[i], x[j], 1);
        score -= 3 * (x[i] != x[j]);
      }
  }
  auto orig = seams;
  GridFlood64 flood(h, w);
  Rows seed(h);
  BestKeeper<int, V> best(score, x);
  SimulatedAnnealing sa(16, 0.2, 4);
  mt19937 rng(103);
  for (int s = 0; s < 30000; s++) {
    int p = rng() % n, a = x[p], b = x[adj[p][rng() % adj[p].size()]];
    if (a == b) continue;
    // ① 受け入れ側は隣接済み。失う側だけを検査する。
    mask[a][p / w] ^= bit(p);
    int first = 0;
    while (first < h && !mask[a][first]) first++;
    bool legal = first < h;
    if (legal) {
      auto row = mask[a][first];
      seed[first] = row & -row;
      legal = flood.run(mask[a], seed) == mask[a];
      seed[first] = 0;
    }
    if (!legal) {
      mask[a][p / w] |= bit(p);
      continue;
    }
    // ② 仮更新して、境界の消滅と新設を調べる。
    int gain = value[p] * ((b == want[p]) - (a == want[p]));
    for (int q : adj[p]) {
      int c = x[q];
      touch(a, c, -1);
      touch(b, c, 1);
      gain += 3 * ((a != c) - (b != c));
    }
    for (int c = 0; c < k; c++)
      for (int j : {a, b})
        if (bool(seams[j][c]) != bool(orig[j][c])) legal = false;
    if (legal && sa.accept(gain, s / 30000.0)) {
      x[p] = b;
      mask[b][p / w] |= bit(p);
      score += gain;
      best.update(score, x);
    } else {
      mask[a][p / w] |= bit(p);
      for (int q : adj[p]) {
        touch(a, x[q], 1);
        touch(b, x[q], -1);
      }
    }
  }
  cout << best.best_score << endl;
  for (int i = 0; i < n; i++) cout << best.best_state[i] << (i % w == w - 1 ? '\n' : ' ');
}
