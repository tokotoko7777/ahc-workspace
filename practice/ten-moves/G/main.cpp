// G ｜ 独立練習帳・問題ごとの実装は「①」を検索。共通部品は出典を併記、ライセンスは末尾。
#include <bits/stdc++.h>
// https://github.com/tokotoko7777/ahc-workspace/blob/2518315db057bda951cb8d9362ff870a029e6f7c/library/best-keeper.hpp
#include <utility>
// Pre-contest public source (created with generative AI):
// https://github.com/tokotoko7777/ahc-precontest-kit/blob/main/library/best-keeper.hpp

// 今までで一番良い解を保存する。
// 使い方:
// BestKeeper<long long, vector<int>> best(score, answer);       // 最大化
// BestKeeper<double, vector<int>> best(cost, answer, false);    // 最小化
template <class Score, class State>
struct BestKeeper {
  Score best_score;
  State best_state;
  bool maximize;

  BestKeeper(Score initial_score, State initial_state, bool maximize = true)
      : best_score(std::move(initial_score)),
        best_state(std::move(initial_state)),
        maximize(maximize) {}

  bool update(const Score& score, const State& state) {
    const bool better = maximize ? best_score < score : score < best_score;
    if (!better) return false;
    best_score = score;
    best_state = state;
    return true;
  }
};

using namespace std;
using V = vector<int>;
using ll = long long;
mt19937 rng(73);
int rnd(int n) { return rng() % n; }
V x;
ll val;
long long tries;
ll score();
void polish();
using Best = BestKeeper<ll, V>;
// 差分を使う問題は -DVERIFY で棄却候補まで検算できる。
void verify(ll expected) {
#ifdef VERIFY
  assert(expected == score());
#else
  (void)expected;
#endif
}

// ① 同じ5本の窯で毎時4件を同時に採点する。
struct Req {
  int a, b, p, q, w;
};
int k, n, m;
vector<vector<Req>> req;
using Heat = array<int, 5>;
const Heat initial = {40, 40, 40, 40, 40};
void read_problem() {
  cin >> k >> n >> m;
  req.assign(n, vector<Req>(m));
  for (auto& row : req)
    for (auto& r : row) cin >> r.a >> r.b >> r.p >> r.q >> r.w;
}
int fire(Heat& h, int i, int a) {
  for (int j = 0; j < k; j++) {
    int d = abs(j - a);
    h[j] = min(99, h[j] * 7 / 8 + (d == 0 ? 20 : d == 1 || d == k - 1 ? 3 : 0));
  }
  int z = 0;
  for (auto r : req[i]) z += r.w * max(0, 15 - abs(h[r.a] - r.p) - abs(h[r.b] - r.q));
  return z;
}
ll score() {
  Heat h = initial;
  int z = 0;
  for (int i = 0; i < n; i++) z += fire(h, i, x[i]);
  return z;
}
void init() {
  Heat h = initial;
  for (int i = 0; i < n; i++) {
    int best = -1, choice = 0;
    for (int j = 0; j < k; j++) {
      Heat g = h;
      int v = fire(g, i, j);
      if (v > best) best = v, choice = j;
    }
    x.push_back(choice);
    fire(h, i, choice);
  }
}
// ② 同じ時刻・同じ温度に戻ったら、残りは記録済みの得点を加えるだけでよい。
vector<Heat> hist;
V prefix;
void replay() {
  hist.resize(n + 1);
  prefix.resize(n + 1);
  hist[0] = initial;
  prefix[0] = 0;
  for (int i = 0; i < n; i++) {
    hist[i + 1] = hist[i];
    prefix[i + 1] = prefix[i] + fire(hist[i + 1], i, x[i]);
  }
  val = prefix[n];
}
int tail(Heat h, int i) {
  int z = 0;
  for (; i < n; i++) {
    if (h == hist[i]) return z + prefix[n] - prefix[i];
    z += fire(h, i, x[i]);
  }
  return z;
}
// ③ 一区間内の全手順を列挙。区間後の余熱も最後まで含めて最良を選ぶ。
void window(int l, int r) {
  int count = 1;
  for (int i = l; i < r; i++) count *= k;
  int best = val, chosen = -1;
  for (int code = 0; code < count; code++) {
    int t = code, z = prefix[l];
    Heat h = hist[l];
    bool diff = false;
    for (int i = l; i < r; i++) {
      diff |= x[i] != t % k;
      z += fire(h, i, t % k);
      t /= k;
    }
    if (!diff) continue;
    tries++;
    z += tail(h, r);
    if (z > best) best = z, chosen = code;
  }
  if (chosen >= 0) {
    for (int i = l; i < r; i++) {
      x[i] = chosen % k;
      chosen /= k;
    }
    replay();
    assert(val == best);
  }
}
void sweep() {
  replay();
  for (int i = 0; i < n; i++) window(i, i + 1);
}
void explore(Best& keep) {
  for (int round = 0; round < 4; round++) {
    x = keep.best_state;
    if (round) {
      int start = rnd(n - 25);
      for (int j = start; j < start + 25; j++) x[j] = rnd(k);
    }
    replay();
    V order;
    for (int i = 0; i + 4 <= n; i += 2) order.push_back(i);
    shuffle(order.begin(), order.end(), rng);
    for (int i : order) window(i, i + 4);
    polish();
    keep.update(val, x);
  }
}

// 厳密に良くなる手だけを採用。最後の一巡では全候補を同じ状態から試す。
void polish() {
  ll before;
  do {
    before = val;
    tries = 0;
    sweep();
    assert(val == score());
  } while (val > before);
}
int main(int argc, char** argv) {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int mode = argc > 1 ? stoi(argv[1]) : 2;
  if (mode < 0 || mode > 3) return 2;
  read_problem();
  init();
  val = score();
  if (mode) polish();
  Best keep(val, x);
  // 0=初期、1=単純手を使い切る、2=通常、3=通常を含む4周
  for (int r = 0; r < (mode == 3 ? 4 : mode == 2 ? 1 : 0); r++) {
    explore(keep);
    x = keep.best_state;
    val = keep.best_score;
    assert(val == score());
    polish();
    keep.update(val, x);
  }
  cerr << val << " " << tries << "\n";
  for (size_t i = 0; i < x.size(); ++i) cout << (i ? " " : "") << x[i];
  cout << "\n";
  return 0;
}

// MIT License
//
// Copyright (c) 2026 tokotoko7777 and contributors
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.
