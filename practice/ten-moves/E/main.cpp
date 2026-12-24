// E ｜ 独立練習帳・問題ごとの実装は「①」を検索。共通部品は出典を併記、ライセンスは末尾。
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

// ① 高さだけを保存する。隙間に横から差し込むことはできない。
int w, n;
struct Slab {
  int k, b[7], t[7];
};
vector<Slab> rock;
void read_problem() {
  cin >> w >> n;
  rock.resize(n);
  for (auto& r : rock) {
    cin >> r.k;
    for (int i = 0; i < r.k; i++) cin >> r.b[i];
    for (int i = 0; i < r.k; i++) cin >> r.t[i];
  }
}
using Sky = array<int, 22>;
int choices(int i) { return 2 * (w - rock[i].k + 1); }
void drop(Sky& h, int i, int u) {
  const auto& r = rock[i];
  int base = -100, j = u / 2;
  for (int a = 0; a < r.k; a++) base = max(base, h[j + a] - r.b[u % 2 ? r.k - 1 - a : a]);
  for (int a = 0; a < r.k; a++) {
    int b = u % 2 ? r.k - 1 - a : a;
    h[j + a] = base + r.b[b] + r.t[b];
  }
}
int value(const Sky& h) {
  int z = 0;
  for (int a : h) z -= a * a;
  return z;
}
ll score() {
  Sky h{};
  for (int i = 0; i < n; i++) drop(h, i, x[i]);
  return value(h);
}
void init() {
  Sky h{};
  for (int i = 0; i < n; i++) {
    int best = INT_MIN, t = 0;
    for (int u = 0; u < choices(i); u++) {
      Sky s = h;
      drop(s, i, u);
      if (value(s) > best) best = value(s), t = u;
    }
    x.push_back(t);
    drop(h, i, t);
  }
}
// ② 変更前の断面から末尾まで落とし直す。後続の手はそのまま。
void sweep() {
  Sky prefix{};
  for (int i = 0; i < n; i++) {
    int pick = x[i];
    for (int u = 0; u < choices(i); u++)
      if (u != x[i]) {
        tries++;
        Sky h = prefix;
        drop(h, i, u);
        for (int j = i + 1; j < n; j++) drop(h, j, x[j]);
        int v = value(h);
        if (v > val) val = v, pick = u;
      }
    x[i] = pick;
    drop(prefix, i, pick);
  }
}
// ③ 同じ断面は残りも同じ。全22列を比較して重複を消し、親番号だけで復元する。
struct Child {
  Sky h;
  int rank, parent, action;
  bool operator<(const Child& b) const {
    return tie(rank, h, parent, action) < tie(b.rank, b.h, b.parent, b.action);
  }
};
void explore(Best& keep) {
  int width = 120;
  vector<Sky> layer(1);
  vector<vector<pair<int, int>>> path(n);
  int noise = rnd(30);
  for (int i = 0; i < n; i++) {
    vector<Child> pool;
    pool.reserve(layer.size() * choices(i));
    for (int p = 0; p < int(layer.size()); p++)
      for (int u = 0; u < choices(i); u++) {
        Sky h = layer[p];
        drop(h, i, u);
        int rough = 0;
        for (int j = 1; j < w; j++) rough += abs(h[j] - h[j - 1]);
        int rank = -value(h) + (i + 1 < n ? rough * noise + rnd(160) : 0);
        pool.push_back({h, rank, p, u});
      }
    sort(pool.begin(), pool.end());
    layer.clear();
    set<Sky> seen;
    for (auto& c : pool)
      if (seen.insert(c.h).second) {
        layer.push_back(c.h);
        path[i].emplace_back(c.parent, c.action);
        if (int(layer.size()) == width) break;
      }
  }
  int p = 0;
  for (int i = n - 1; i >= 0; i--) {
    auto [q, u] = path[i][p];
    x[i] = u;
    p = q;
  }
  val = score();
  assert(val == value(layer[0]));
  polish();
  keep.update(val, x);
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
