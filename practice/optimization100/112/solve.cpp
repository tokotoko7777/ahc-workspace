// 112  夜光虫の波紋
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
  int n, T;
  cin >> n >> T;
  struct State {
    V a, sleep, path;
    int score = 0;
  };
  State s{V(n), V(n), {}};
  V w(n), feed(T);
  for (int& x : s.a) cin >> x;
  for (int& x : w) cin >> x;
  for (int& x : feed) cin >> x;
  SimpleBeamSearch<State, int> beam(s, 48);
  for (int t = 0; t < T; t++) {
    auto next = [&](const State& p, auto emit) {
      for (int i = 0; i < n; i++) {
        State c = p;
        c.path.push_back(i);
        c.a[i] += feed[t];
        fill(c.sleep.begin(), c.sleep.end(), 0);
        V flash;
        flash.reserve(n);
        for (int d = 1;; ++d) {
          flash.clear();
          for (int j = 0; j < n; j++)
            if (c.a[j] >= 4) flash.push_back(j);
          if (flash.empty()) break;
          for (int j : flash) {
            if (!p.sleep[j]) c.score += (d + 1) * w[j];
            c.sleep[j] = 1;
            c.a[j] -= 4;
            c.a[(j + n - 1) % n]++;
            c.a[(j + 1) % n]++;
          }
        }
        emit(std::move(c));
      }
    };
    auto rank = [&](const State& p) {
      int z = p.score * 4;
      if (t + 1 < T)
        for (int i = 0; i < n; i++)
          if (!p.sleep[i] && p.a[i] == 3) z += w[i];
      return z;
    };
    beam.step_each(next, rank);
  }
  auto& ans = beam.best();
  cout << ans.score << '\n';
  for (int i : ans.path) cout << i << " ";
  cout << '\n';
}
