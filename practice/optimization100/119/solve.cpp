// 119  雲母を切り出す二枚刃
#include "library/simple-beam-search.hpp"
#include "library/best-keeper.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using V = vector<int>;
using PI = pair<int, int>;
using VI = vector<vector<int>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int H, W, A, P;
  cin >> H >> W >> A >> P;
  VI sum(H, V(W + 1));
  for (auto& row : sum)
    for (int i = 0, v; i < W; i++) {
      cin >> v;
      row[i + 1] = row[i] + v;
    }
  struct State {
    int l = 0, r = 0, dl = 0, dr = 0, area = 0, z = 0;
    vector<PI> path;
  };
  auto extend = [&](State& a, int y, int l, int r) {
    int u = l - a.l, v = r - a.r;
    if (y >= 2) a.z -= P * (abs(u - a.dl) + abs(v - a.dr));
    a.z += sum[y][r] - sum[y][l];
    a.area += r - l;
    a.l = l;
    a.r = r;
    a.dl = u;
    a.dr = v;
    a.path.emplace_back(l, r);
  };
  State flat;
  for (int y = 0; y < H; y++) extend(flat, y, 0, A / H + (y < A % H));
  BestKeeper<int, State> best(flat.z, flat);
  SimpleBeamSearch<State, int> beam(State{}, 160);
  for (int y = 0; y < H; y++) {
    int d = H - y - 1;
    auto extra = [&](int room) {
      int t = min(room, d);
      return t * (t + 1) / 2 + (d - t) * room;
    };
    bool ok = beam.step_each(
        [&](const State& a, auto emit) {
          for (int l = y ? max(0, a.l - 1) : 0; l < (y ? min(W, a.l + 2) : W); l++)
            for (int r = y ? max(l + 1, a.r - 1) : l + 1; r <= (y ? min(W, a.r + 1) : W);
                 r++) {
              int w = r - l, need = A - a.area - w;
              int t = min(d, (w - 1) / 2);
              int lo = t * w - t * (t + 1) + (d - t), hi = d * w + extra(l) + extra(W - r);
              if (need < lo || need > hi) continue;
              State b = a;
              extend(b, y, l, r);
              emit(std::move(b));
            }
        },
        [](const State& a) { return a.z; });
    if (!ok) break;
  }
  auto& ans = beam.best();
  if (int(ans.path.size()) == H) best.update(ans.z, ans);
  cout << best.best_score << '\n';
  for (auto [l, r] : best.best_state.path) cout << l << " " << r << '\n';
}
