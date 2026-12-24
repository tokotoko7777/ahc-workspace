// 115  天文台の最後の乾板
#include "library/simple-beam-search.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using V = vector<int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, T, K;
  cin >> n >> T >> K;
  V h(n), v(n);
  for (int i = 0; i < n; i++) cin >> h[i] >> v[i];
  struct State {
    V id, light, path;
    int used = 0, paid = 0;
  };
  auto value = [&](int i, int x) {
    int d = h[i] - x;
    return max(0, v[i] - d * d);
  };
  SimpleBeamSearch<State, int> beam({V(K, -1), V(K), {}}, 52);
  for (int t = 0; t < T; t++) {
    V e(n);
    for (int& x : e) cin >> x;
    auto next = [&](const State& p, auto emit) {
      State rest = p;
      rest.path.push_back(-1);
      emit(std::move(rest));
      int empty = find(p.id.begin(), p.id.end(), -1) - p.id.begin();
      for (int i = 0; i < n; i++)
        if (e[i]) {
          bool fresh = !(p.used >> i & 1);
          for (int k = 0; k < K; k++) {
            if (fresh ? (empty < K && k != empty) : p.id[k] != i) continue;
            State c = p;
            if (fresh) {
              if (c.id[k] != -1) c.paid += value(c.id[k], c.light[k]);
              c.used |= 1 << i;
              c.id[k] = i;
              c.light[k] = 0;
            }
            c.light[k] += e[i];
            c.path.push_back(k * n + i);
            emit(std::move(c));
          }
        }
    };
    auto rank = [&](const State& p) {
      int z = p.paid;
      for (int k = 0; k < K; k++)
        if (p.id[k] >= 0) {
          int i = p.id[k], x = p.light[k], now = value(i, x);
          if (t + 1 < T && x < h[i]) now = max(now, 2 * v[i] * x / (3 * h[i]));
          z += now;
        }
      return z;
    };
    beam.step_each(next, rank);
  }
  auto& a = beam.best();
  int z = a.paid;
  for (int k = 0; k < K; k++)
    if (a.id[k] >= 0) z += value(a.id[k], a.light[k]);
  cout << z << '\n';
  for (int q : a.path) cout << (q < 0 ? -1 : q / n) << " " << q % n << '\n';
}
