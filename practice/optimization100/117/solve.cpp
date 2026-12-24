// 117  うわさの満ちる前に
#include "library/simple-beam-search.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using V = vector<int>;
using VI = vector<vector<int>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, m, S, K, T;
  cin >> n >> m >> S >> K >> T;
  struct State {
    V side, path;
    int rank = 0;
  };
  State root{V(n), {}};
  for (int j = 0; j < S; j++) {
    int i;
    cin >> i;
    root.side[i] = -1;
  }
  V q(n), w(n);
  VI in(n);
  for (int i = 0; i < n; i++) cin >> q[i] >> w[i];
  for (int j = 0; j < m; j++) {
    int u, v;
    cin >> u >> v;
    in[v].push_back(u);
  }
  auto spread = [&](V& a) {
    V b = a;
    for (int i = 0; i < n; i++)
      if (!a[i]) {
        int bad = 0, good = 0;
        for (int j : in[i]) {
          bad += a[j] < 0;
          good += a[j] > 0;
        }
        if (bad >= q[i])
          b[i] = -1;
        else if (good >= q[i])
          b[i] = 1;
      }
    if (a == b) return false;
    a.swap(b);
    return true;
  };
  auto forecast = [&](V a, int days) {
    while (days-- > 0 && spread(a)) {
    }
    int z = 0;
    for (int i = 0; i < n; i++) z += a[i] * w[i];
    return z;
  };
  SimpleBeamSearch<State, int> beam(root, 18);
  for (int t = 0; t < K; t++) {
    beam.step_each(
        [&](const State& p, auto emit) {
          for (int i = -1; i < n; i++)
            if (i < 0 || !p.side[i]) {
              State c = p;
              c.path.push_back(i);
              if (i >= 0) c.side[i] = 1;
              spread(c.side);
              c.rank = forecast(c.side, T - t - 1);
              emit(std::move(c));
            }
        },
        [](const State& s) { return s.rank; });
  }
  auto& a = beam.best();
  cout << a.rank << '\n';
  for (int i : a.path) cout << i << " ";
  cout << '\n';
}
