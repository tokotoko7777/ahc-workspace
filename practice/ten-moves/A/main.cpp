// A ｜ 独立練習帳・問題ごとの実装は「①」を検索。共通部品は出典を併記、ライセンスは末尾。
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

// https://github.com/tokotoko7777/ahc-workspace/blob/2518315db057bda951cb8d9362ff870a029e6f7c/library/hungarian.hpp
#include <cassert>
#include <limits>
#include <type_traits>
#include <vector>
// Pre-contest public source (created with generative AI):
// https://github.com/tokotoko7777/ahc-precontest-kit/blob/main/library/hungarian.hpp

// 正方形のcost[row][column]に対する、合計費用最小の1対1割り当て。
// 戻り値answer[row]は、そのrowへ割り当てたcolumn番号。
//
// 使い方:
// vector<vector<long long>> cost = {
//     {4, 1, 3}, {2, 0, 5}, {3, 2, 2}};
// vector<int> answer = hungarian_minimum_assignment(cost);
// // answer == {1, 0, 2}、合計費用は5
//
// Costにはlong longやdoubleなどの符号付き数値型を使う。
// 計算量は行数をNとして O(N^3)、追加メモリは O(N)。
template <class Cost>
std::vector<int> hungarian_minimum_assignment(
    const std::vector<std::vector<Cost>>& cost) {
  static_assert(std::is_signed_v<Cost> || std::is_floating_point_v<Cost>);
  const int size = static_cast<int>(cost.size());
  if (size == 0) return {};
  for (const auto& row : cost) {
    assert(static_cast<int>(row.size()) == size);
  }

  const Cost infinity = std::numeric_limits<Cost>::max() / Cost{4};
  std::vector<Cost> row_potential(size + 1);
  std::vector<Cost> column_potential(size + 1);
  std::vector<int> matched_row(size + 1);
  std::vector<int> previous_column(size + 1);

  for (int row = 1; row <= size; ++row) {
    matched_row[0] = row;
    int current_column = 0;
    std::vector<Cost> minimum_slack(size + 1, infinity);
    std::vector<char> used(size + 1, false);

    do {
      used[current_column] = true;
      const int current_row = matched_row[current_column];
      Cost delta = infinity;
      int next_column = 0;
      for (int column = 1; column <= size; ++column) {
        if (used[column]) continue;
        const Cost slack = cost[current_row - 1][column - 1]
                         - row_potential[current_row]
                         - column_potential[column];
        if (slack < minimum_slack[column]) {
          minimum_slack[column] = slack;
          previous_column[column] = current_column;
        }
        if (minimum_slack[column] < delta) {
          delta = minimum_slack[column];
          next_column = column;
        }
      }

      for (int column = 0; column <= size; ++column) {
        if (used[column]) {
          row_potential[matched_row[column]] += delta;
          column_potential[column] -= delta;
        } else {
          minimum_slack[column] -= delta;
        }
      }
      current_column = next_column;
    } while (matched_row[current_column] != 0);

    do {
      const int next_column = previous_column[current_column];
      matched_row[current_column] = matched_row[next_column];
      current_column = next_column;
    } while (current_column != 0);
  }

  std::vector<int> answer(size);
  for (int column = 1; column <= size; ++column) {
    answer[matched_row[column] - 1] = column - 1;
  }
  return answer;
}

// https://github.com/tokotoko7777/ahc-workspace/blob/2518315db057bda951cb8d9362ff870a029e6f7c/library/simulated-annealing.hpp
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <random>
#include <stdexcept>
// Pre-contest public source (created with generative AI):
// https://github.com/tokotoko7777/ahc-precontest-kit/blob/main/library/simulated-annealing.hpp

// 進捗率を自分で渡す焼きなまし。
// 使い方:
// SimulatedAnnealing sa(100.0, 1.0, 123);
// while (!timer.is_over()) {
//   // BatchedTimer なら同じ進捗率が続く間は温度を再計算しない。
//   sa.set_progress(timer.cached_progress());
//   double improvement = new_score - current_score;  // 最大化
//   if (sa.accept(improvement)) { ... }
// }
//
// 従来どおり sa.accept(improvement, progress) と書いてもよい。
struct SimulatedAnnealing {
  double start_temperature;
  double end_temperature;
  std::mt19937_64 engine;
  mutable double log_start_temperature = 0.0;
  mutable double log_temperature_ratio = 0.0;
  double cached_progress_value = 0.0;
  mutable double cached_temperature_value;
  mutable double cached_inverse_temperature_value;

 private:
  bool linear_schedule_value = false;
  double cooling_power_value = 1.0;
  mutable double prepared_start_temperature = 0.0;
  mutable double prepared_end_temperature = 0.0;

  static void validate_temperatures(double start_value, double end_value) {
    if (!(start_value > 0.0) || !std::isfinite(start_value) ||
        !(end_value > 0.0) || !std::isfinite(end_value)) {
      throw std::invalid_argument("temperatures must be positive and finite");
    }
  }

  double shape_progress(double progress) const {
    if (cooling_power_value == 1.0) return progress;
    return std::pow(progress, cooling_power_value);
  }

  double temperature_from_prepared_settings(double progress) const {
    if (progress <= 0.0) return start_temperature;
    if (progress >= 1.0) return end_temperature;

    const double shaped_progress = shape_progress(progress);
    if (linear_schedule_value) {
      return start_temperature +
             (end_temperature - start_temperature) * shaped_progress;
    }
    return std::exp(
        log_start_temperature + log_temperature_ratio * shaped_progress);
  }

  void refresh_cached_temperature() const {
    cached_temperature_value =
        temperature_from_prepared_settings(cached_progress_value);
    cached_inverse_temperature_value = 1.0 / cached_temperature_value;
  }

  // 以前からpublicだった温度を直接書き換えたコードにも対応する。
  void synchronize_temperature_settings() const {
    if (start_temperature == prepared_start_temperature &&
        end_temperature == prepared_end_temperature) {
      return;
    }
    validate_temperatures(start_temperature, end_temperature);
    prepared_start_temperature = start_temperature;
    prepared_end_temperature = end_temperature;
    log_start_temperature = std::log(start_temperature);
    log_temperature_ratio =
        std::log(end_temperature) - log_start_temperature;
    refresh_cached_temperature();
  }

  double acceptance_exponent(double worsening_value) const {
    // 普通の温度では速い乗算を維持する。極小温度で1/Tがinfに
    // なった時だけ除算し、worsening_valueと温度の比を失わない。
    if (std::isfinite(cached_inverse_temperature_value)) {
      return worsening_value * cached_inverse_temperature_value;
    }
    return worsening_value / cached_temperature_value;
  }

  bool accept_worsening(double exponent) {
    // 従来と同じく、悪化手では必ず乱数をちょうど1個消費する。
    const double random_value = random_01();
    // exp(-37) は random_01() の最小の正値 2^-53 より小さい。
    // random_value==0 の時だけunderflowを含めて従来式で確認する。
    if (exponent <= -37.0 && random_value != 0.0) return false;
    return random_value < std::exp(exponent);
  }

 public:
  SimulatedAnnealing(
      double start_temperature_value,
      double end_temperature_value,
      std::uint64_t seed = 0)
      : start_temperature(start_temperature_value),
        end_temperature(end_temperature_value),
        engine(seed),
        cached_temperature_value(start_temperature_value),
        cached_inverse_temperature_value(0.0) {
    set_temperatures(start_temperature_value, end_temperature_value);
  }

  // 探索途中で温度範囲を変える時はこちらが分かりやすい。
  // 以前どおりpublic fieldを直接変えても、次回利用時に自動同期する。
  void set_temperatures(double new_start, double new_end) {
    validate_temperatures(new_start, new_end);
    start_temperature = new_start;
    end_temperature = new_end;
    prepared_start_temperature = start_temperature;
    prepared_end_temperature = end_temperature;
    log_start_temperature = std::log(start_temperature);
    log_temperature_ratio =
        std::log(end_temperature) - log_start_temperature;
    refresh_cached_temperature();
  }

  // 指数冷却が既定。必要な時だけ線形冷却へ切り替えられる。
  void use_linear_schedule() {
    synchronize_temperature_settings();
    linear_schedule_value = true;
    refresh_cached_temperature();
  }

  void use_geometric_schedule() {
    synchronize_temperature_settings();
    linear_schedule_value = false;
    refresh_cached_temperature();
  }

  // 1より大きいと高温を長く保ち、1未満なら早めに冷える。
  void set_cooling_power(double power) {
    if (!(power > 0.0) || !std::isfinite(power)) {
      throw std::invalid_argument("cooling power must be positive and finite");
    }
    synchronize_temperature_settings();
    cooling_power_value = power;
    refresh_cached_temperature();
  }

  double temperature(double progress) const {
    if (std::isnan(progress)) {
      throw std::invalid_argument("progress must not be NaN");
    }
    progress = std::clamp(progress, 0.0, 1.0);
    synchronize_temperature_settings();
    return temperature_from_prepared_settings(progress);
  }

  // 同じ progress を繰り返し渡しても温度は最初の1回しか計算しない。
  void set_progress(double progress) {
    if (std::isnan(progress)) {
      throw std::invalid_argument("progress must not be NaN");
    }
    progress = std::clamp(progress, 0.0, 1.0);
    synchronize_temperature_settings();
    if (progress == cached_progress_value) return;
    cached_progress_value = progress;
    refresh_cached_temperature();
  }

  double cached_progress() const { return cached_progress_value; }

  double current_temperature() const {
    synchronize_temperature_settings();
    return cached_temperature_value;
  }

  // 現在の温度で、この得点差を採用する確率。温度調整の確認用。
  template <class Score>
  double acceptance_probability(Score improvement) const {
    const double value = static_cast<double>(improvement);
    if (std::isnan(value)) return 0.0;
    if (value >= 0.0) return 1.0;
    synchronize_temperature_settings();
    return std::exp(acceptance_exponent(value));
  }

  template <class Score>
  double acceptance_probability(Score improvement, double progress) const {
    const double value = static_cast<double>(improvement);
    const double selected_temperature = temperature(progress);
    if (std::isnan(value)) return 0.0;
    if (value >= 0.0) return 1.0;
    return std::exp(value / selected_temperature);
  }

  // d点悪化する手をprobabilityで採用したい時の温度を返す。
  static double temperature_for_acceptance(
      double typical_worsening,
      double probability) {
    if (!(typical_worsening > 0.0) ||
        !std::isfinite(typical_worsening) ||
        !(probability > 0.0 && probability < 1.0) ||
        !std::isfinite(probability)) {
      throw std::invalid_argument(
          "worsening must be positive and probability must be in (0, 1)");
    }
    const double result = -typical_worsening / std::log(probability);
    if (!(result > 0.0) || !std::isfinite(result)) {
      throw std::invalid_argument("calculated temperature is not finite");
    }
    return result;
  }

  // mt19937_64 の上位53bitから [0, 1) の double を作る。
  // uniform_real_distribution を熱いループで毎回作らない。
  double random_01() {
    constexpr double inverse = 1.0 / 9007199254740992.0;  // 2^53
    return static_cast<double>(engine() >> 11) * inverse;
  }

  // この試行が採用されるために必要な最小improvementを先に乱数で決める。
  // 戻り値は必ず0以下で、通常のacceptと同じ条件は
  //   improvement > draw_acceptance_threshold()
  // になる。重い差分計算へこの値を渡すと、「ここから計算しても閾値を
  // 超えない」と分かった時点で安全に打ち切れる。
  // このAPIは良化手を含む全試行で乱数を1個消費するため、accept()と乱数列は
  // 一致しないが、各手の採用確率は同じ。
  double draw_acceptance_threshold() {
    synchronize_temperature_settings();
    return cached_temperature_value * std::log(random_01());
  }

  template <class Score>
  bool accept_with_threshold(Score improvement, double threshold) const {
    const double value = static_cast<double>(improvement);
    if (std::isnan(value) || std::isnan(threshold)) return false;
    return value > threshold;
  }

  // improvement は「変更後がどれだけ良くなるか」。
  // 最大化: new_score - current_score
  // 最小化: current_cost - new_cost
  template <class Score>
  bool accept(Score improvement) {
    const double value = static_cast<double>(improvement);
    if (std::isnan(value)) return false;
    if (value >= 0.0) return true;

    synchronize_temperature_settings();
    return accept_worsening(acceptance_exponent(value));
  }

  template <class Score>
  bool accept(Score improvement, double progress) {
    set_progress(progress);
    return accept(improvement);
  }
};

// ① タイル番号と回転数をまとめて 4*id + 回転数 とする。
int w, k, n;
vector<array<int, 4>> tile, nb;
void read_problem() {
  cin >> w >> k;
  n = w * w;
  tile.resize(n);
  nb.resize(n);
  for (int i = 0; i < n; i++) {
    for (int& z : tile[i]) cin >> z;
    nb[i] = {i >= w ? i - w : -1, i % w < w - 1 ? i + 1 : -1, i + w < n ? i + w : -1,
             i % w ? i - 1 : -1};
  }
}
void init() {
  for (int i = 0; i < n; i++) x.push_back(i * 4);
}
int face(int a, int d) { return tile[a / 4][(d + 4 - a % 4) % 4]; }
int bond(int a, int b, int d) {
  int h = abs(face(a, d) - face(b, d ^ 2));
  h = min(h, k - h);
  return h == 0 ? 16 : h == 1 ? 4 : h == 2 ? 1 : 0;
}
ll score() {
  int z = 0;
  for (int i = 0; i < n; i++)
    for (int d : {1, 2})
      if (nb[i][d] >= 0) z += bond(x[i], x[nb[i][d]], d);
  return z;
}
// ② 隣接する2枚を交換するときは、共有する継ぎ目を1回だけ数える。
int side(int i, int t, int skip = -1) {
  int z = 0;
  for (int d = 0; d < 4; d++) {
    int j = nb[i][d];
    if (j >= 0 && j != skip) z += bond(t, x[j], d);
  }
  return z;
}
void trial(int i, int j, int a, int b, SimulatedAnnealing* sa = nullptr) {
  ++tries;
  auto around = [&]() { return side(i, x[i]) + (j == i ? 0 : side(j, x[j], i)); };
  int u = x[i], v = x[j], old = around();
  x[i] = a;
  x[j] = b;
  int gain = around() - old;
  verify(val + gain);
  if (sa ? sa->accept(gain) : gain > 0)
    val += gain;
  else
    x[i] = u, x[j] = v;
}
void sweep() {
  for (int i = 0; i < n; i++) {
    for (int r = 1; r <= 3; r++) {
      int t = x[i] / 4 * 4 + (x[i] + r) % 4;
      trial(i, i, t, t);
    }
    for (int j = 0; j < i; j++) trial(i, j, x[j], x[i]);
  }
}
// ③ 市松模様の片側だけなら、各マスの最良の回転は独立。割当を厳密に解く。
void recolor(int p) {
  V pos;
  for (int i = 0; i < n; i++)
    if ((i / w + i % w) % 2 == p) pos.push_back(i);
  int m = pos.size();
  vector<V> cost(m, V(m, 1)), choice = cost;
  for (int i = 0; i < m; i++)
    for (int j = 0; j < m; j++)
      for (int r = 0; r < 4; r++) {
        int t = x[pos[j]] / 4 * 4 + r, c = -side(pos[i], t);
        if (c < cost[i][j]) cost[i][j] = c, choice[i][j] = t;
      }
  V match = hungarian_minimum_assignment(cost);
  for (int i = 0; i < m; i++) x[pos[i]] = choice[i][match[i]];
  ll next = score();
  assert(next >= val);
  val = next;
}
void explore(Best& keep) {
  SimulatedAnnealing sa(9, 0.65, rng());
  const int steps = 220000;
  for (int t = 0; t < steps; t++) {
    if (t % 22000 == 0) {
      recolor(t / 22000 % 2);
      keep.update(val, x);
    }
    sa.set_progress(double(t) / steps);
    int i = rnd(n), j = rnd(n);
    if (i == j) continue;
    trial(i, j, x[j] / 4 * 4 + rnd(4), x[i] / 4 * 4 + rnd(4), &sa);
    keep.update(val, x);
  }
  for (int p : {0, 1, 0, 1}) recolor(p);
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
