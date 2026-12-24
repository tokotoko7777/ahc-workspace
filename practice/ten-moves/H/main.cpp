// H ｜ 独立練習帳・問題ごとの実装は「①」を検索。共通部品は出典を併記、ライセンスは末尾。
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

// ① 円周上の4点。片方の弦をまたぐなら内側で交差する。
int n, fee;
vector<V> price;
void read_problem() {
  cin >> n >> fee;
  price.assign(n, V(n));
  for (int i = 0; i < n; i++)
    for (int j = i + 1; j < n; j++) {
      cin >> price[i][j];
      price[j][i] = price[i][j];
    }
}
void init() {
  x.resize(n);
  iota(x.begin(), x.end(), 0);
}
int toll(int a, int b, int c, int d) {
  if (a > b) swap(a, b);
  return ((a < c && c < b) != (a < d && d < b)) ? fee : 0;
}
ll score() {
  int z = 0;
  for (int i = 0; i < n; i += 2) {
    z += price[x[i]][x[i + 1]];
    for (int j = 0; j < i; j += 2) z -= toll(x[i], x[i + 1], x[j], x[j + 1]);
  }
  return z;
}
// ② 外側の弦との交差費用を、新しい弦1本ごとに先払いする。
void mend(const V& edges) {
  int m = edges.size() * 2;
  V inside(n), v;
  for (int e : edges) {
    inside[e] = 1;
    v.push_back(x[e]);
    v.push_back(x[e + 1]);
  }
  int worth[10][10] = {};
  for (int i = 0; i < m; i++)
    for (int j = i + 1; j < m; j++) {
      int z = price[v[i]][v[j]];
      for (int k = 0; k < n; k += 2)
        if (!inside[k]) z -= toll(v[i], v[j], x[k], x[k + 1]);
      worth[i][j] = z;
    }
  // ③ 残った最小番号の相手を選ぶ。10点で 9*7*5*3=945 通り。
  V now(m), best;
  int opt = INT_MIN, old = 0;
  auto dfs = [&](auto&& self, int mask, int p, int z) -> void {
    if (!mask) {
      if (best.empty()) old = z;
      if (z > opt) best = now, opt = z;
      return;
    }
    int a = countr_zero(unsigned(mask));
    mask ^= 1 << a;
    for (int rem = mask; rem; rem &= rem - 1) {
      int b = countr_zero(unsigned(rem)), u = v[a], w = v[b];
      int s = z + worth[a][b];
      for (int j = 0; j < p; j += 2) s -= toll(u, w, now[j], now[j + 1]);
      now[p] = u;
      now[p + 1] = w;
      self(self, mask ^ (1 << b), p + 2, s);
    }
  };
  dfs(dfs, (1 << m) - 1, 0, 0);  // 最初の葉だけが元の組合せ
  if (opt > old) {
    val += opt - old;
    for (int i = 0; i < m; i++) x[edges[i / 2] + i % 2] = best[i];
    verify(val);
  }
}
void sweep() {
  for (int i = 0; i < n; i += 2)
    for (int j = 0; j < i; j += 2) {
      tries += 2;
      mend({j, i});
    }
}
void explore(Best& keep) {
  for (int round = 0; round < 7; round++) {
    x = keep.best_state;
    if (round) {
      for (int t = 0; t < 9; t++) swap(x[rnd(n)], x[rnd(n)]);
    }
    val = score();
    for (int t = 0; t < 180; t++) {
      V choice;
      while (choice.size() < 5) {
        int a = 2 * rnd(n / 2);
        if (find(choice.begin(), choice.end(), a) == choice.end()) choice.push_back(a);
      }
      mend(choice);
    }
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
