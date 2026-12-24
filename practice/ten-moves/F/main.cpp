// F ｜ 独立練習帳・問題ごとの実装は「①」を検索。共通部品は出典を併記、ライセンスは末尾。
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

// ① 写真 b を置く瞬間、両端の写真のうち片方だけ置いてあれば得点。
struct Vote {
  int a, b, c, w;
};
int n, m;
vector<Vote> votes;
vector<V> related, middle;
V pos;
void read_problem() {
  cin >> n >> m;
  votes.resize(m);
  related.resize(n);
  middle.resize(n);
  for (int i = 0; i < m; i++) {
    auto& v = votes[i];
    cin >> v.a >> v.b >> v.c >> v.w;
    for (int id : {v.a, v.b, v.c}) related[id].push_back(i);
    middle[v.b].push_back(i);
  }
}
void init() {
  x.resize(n);
  iota(x.begin(), x.end(), 0);
}
ll score() {
  V seen(n);
  int z = 0;
  for (int b : x) {
    for (int i : middle[b]) {
      auto v = votes[i];
      if (seen[v.a] != seen[v.c]) z += v.w;
    }
    seen[b] = 1;
  }
  return z;
}
// ② 2枚のどちらかを含む注文だけ見直す。両方を含む場合の二重計上に注意。
int around(int a, int b) {
  int z = 0;
  auto add = [&](Vote v) {
    if ((pos[v.a] < pos[v.b]) != (pos[v.c] < pos[v.b])) z += v.w;
  };
  for (int i : related[a]) add(votes[i]);
  for (int i : related[b]) {
    auto v = votes[i];
    if (v.a != a && v.b != a && v.c != a) add(v);
  }
  return z;
}
void sweep() {
  pos.resize(n);
  for (int i = 0; i < n; i++) pos[x[i]] = i;
  for (int i = 0; i < n; i++)
    for (int j = 0; j < i; j++) {
      tries++;
      int a = x[i], b = x[j], old = around(a, b);
      swap(pos[a], pos[b]);
      swap(x[i], x[j]);
      int gain = around(a, b) - old;
      verify(val + gain);
      if (gain > 0)
        val += gain;
      else {
        swap(pos[a], pos[b]);
        swap(x[i], x[j]);
      }
    }
}
// ③ 偶然に分けた2列の内部順だけを固定。どの順で合流するかをDPで厳密に解く。
void weave() {
  V A, B, side(n), at(n);
  for (int v : x) {
    side[v] = rnd(2);
    V& row = side[v] ? B : A;
    at[v] = row.size();
    row.push_back(v);
  }
  int h = A.size(), w = B.size();
  vector<V> dp(h + 1, V(w + 1, -1)), parent = dp;
  dp[0][0] = 0;
  for (int i = 0; i <= h; i++)
    for (int j = 0; j <= w; j++) {
      auto seen = [&](int v) { return at[v] < (side[v] ? j : i); };
      auto put = [&](int v, int r, int s) {
        int z = dp[i][j];
        for (int id : middle[v]) {
          auto q = votes[id];
          if (seen(q.a) != seen(q.c)) z += q.w;
        }
        if (z > dp[r][s]) dp[r][s] = z, parent[r][s] = v;
      };
      if (i < h) put(A[i], i + 1, j);
      if (j < w) put(B[j], i, j + 1);
    }
  assert(dp[h][w] >= score());
  val = dp[h][w];
  for (int p = n - 1; p >= 0; p--) {
    x[p] = parent[h][w];
    if (side[x[p]])
      w--;
    else
      h--;
  }
  verify(val);
}
void explore(Best& keep) {
  for (int it = 0; it < 120; it++) {
    if (it && it % 8 == 0) {
      x = keep.best_state;
      int len = 8 + rnd(48), i = rnd(n - len + 1);
      reverse(x.begin() + i, x.begin() + i + len);
    }
    weave();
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
