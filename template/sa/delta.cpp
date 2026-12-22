// AHC_SOURCE: template/sa/delta.cpp
// Source: https://github.com/tokotoko7777/ahc-workspace/blob/docs/ahc-library-copy-parts/template/sa/delta.cpp
// 焼きなまし（差分評価・採用時だけ更新）。全文を main.cpp に貼り、定数と Problem を変更する。
// 例: N (0..60) と N 組の x y。全点を一度ずつ訪れる順番 (0 始まり) を出力。
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <optional>
#include <random>
#include <string>
#include <utility>
#include <vector>

constexpr int TIME_LIMIT_MS = 1800;  // 2 秒なら入出力・重い 1 手に余裕を取る
constexpr double START_TEMPERATURE = 10.0, END_TEMPERATURE = 0.1;  // 正、改善量と同じ単位
constexpr std::uint64_t SEED = 0;

struct Problem {
    using Score = long long;  // 最大化。距離最小化なら -距離で統一
    using State = std::vector<int>;
    struct Move { int i, j; };
    int n = 0;
    std::vector<int> x, y;

    bool read_input() {
        if (!(std::cin >> n) || n < 0 || n > 60) return false;
        x.resize(n);
        y.resize(n);
        for (int i = 0; i < n; ++i) std::cin >> x[i] >> y[i];
        return bool(std::cin);
    }
    State make_initial_state() const {
        State order(n);
        std::iota(order.begin(), order.end(), 0);  // 必ず合法な完成解
        return order;
    }
    void print_answer(const State& order) const {
        for (int i = 0; i < n; ++i) std::cout << (i ? " " : "") << order[i];
        std::cout << '\n';
    }
    Score edge(int a, int b) const {
        return -std::abs(1LL * x[a] - x[b]) - std::abs(1LL * y[a] - y[b]);
    }
    Score full_score(const State& order) const {
        Score score = 0;
        for (int k = 1; k < n; ++k) score += edge(order[k - 1], order[k]);
        return score;  // 始点には戻らない
    }

    bool can_search() const { return n >= 2; }
    // 異なる 2 点を交換。合法な候補を作れない試行は std::nullopt。
    std::optional<Move> propose_move(
        const State&, std::mt19937_64& rng, double /*progress*/) const {
        int i = std::uniform_int_distribution<int>(0, n - 1)(rng);
        int j = std::uniform_int_distribution<int>(0, n - 2)(rng);
        if (j >= i) ++j;
        return Move{std::min(i, j), std::max(i, j)};
    }
    // current を変更せず「新 - 旧」を返す。不合法なら std::nullopt。
    std::optional<Score> evaluate_move(
        const State& s, const Move& m, double /*threshold*/) const {
        auto [i, j] = m;  // i < j
        auto after = [&](int k) { return s[k == i ? j : k == j ? i : k]; };
        Score delta = 0;
        auto add_edge = [&](int k) {
            if (k < 0 || k + 1 >= n) return;
            delta += edge(after(k), after(k + 1)) - edge(s[k], s[k + 1]);
        };
        add_edge(i - 1);
        add_edge(i);
        if (j - 1 != i) add_edge(j - 1);  // 隣接なら共有する辺は 1 回だけ
        add_edge(j);
        return delta;
    }
    void apply_move(State& s, const Move& m) const {
        std::swap(s[m.i], s[m.j]);  // キャッシュを持つ問題ではここで更新
    }
};

// 以下は探索。引数なしで時間制、ローカルでは第 1 引数で試行数を固定できる。
int main(int argc, char** argv) {
    using Clock = std::chrono::steady_clock;
    const auto start = Clock::now();
    const long long limit = argc > 1 ? std::stoll(argv[1]) : -1;
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    Problem p;
    if (!p.read_input()) return 1;
    auto current = p.make_initial_state();
    auto score = p.full_score(current);
    auto best = current;
    auto best_score = score;
    std::mt19937_64 rng(SEED);
    std::exponential_distribution<double> exponential(1.0);
    long long steps = 0, accepted = 0;
    while (p.can_search()) {
        double progress;
        if (limit >= 0) {
            if (steps >= limit) break;
            progress = double(steps) / std::max(1LL, limit - 1);
        } else {
            const double ms = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
            if (ms >= TIME_LIMIT_MS) break;
            progress = ms / TIME_LIMIT_MS;
        }
        ++steps;
        const double temp = START_TEMPERATURE * std::pow(END_TEMPERATURE / START_TEMPERATURE, progress);
        // 改善は必ず採用。悪化は確率 exp(改善量 / 温度) で採用する。
        const double threshold = -temp * exponential(rng);
        auto move = p.propose_move(current, rng, progress);
        if (!move) continue;
        auto delta = p.evaluate_move(current, *move, threshold);
        if (!delta) continue;
#ifdef AHC_VERIFY
        auto check = current;
        p.apply_move(check, *move);
        assert(p.full_score(check) == score + *delta);
        p.apply_move(check, *move);  // この交換は同じ手で元に戻せる
        assert(check == current && p.full_score(check) == score);
#endif
        if (*delta < threshold) continue;  // 厳密な山登りなら *delta <= 0 で棄却
        p.apply_move(current, *move);
        score += *delta;
        ++accepted;
        if (score > best_score) {
            best_score = score;
            best = current;
        }
    }
    p.print_answer(best);
    std::cerr << "steps=" << steps << " accepted=" << accepted << " best_score=" << best_score << '\n';
}
