// AHC_SOURCE: examples/route/sa/delta.cpp
// Source: https://github.com/tokotoko7777/ahc-workspace/blob/docs/ahc-search-skeletons/examples/route/sa/delta.cpp
// 差分評価の焼きなまし。経路の完成例。入力と出力は examples/route/README.md を参照。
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

constexpr int TIME_LIMIT_MS = 1800;  // 2 秒制の例。入出力・重い 1 手に余裕を取る
constexpr std::uint64_t SEED = 0;
constexpr double LOSS_SCALE = 0;  // 0 で自動。正の値なら代表的な悪化量を固定

// ===== 問題部 =====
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

    bool can_search(const State&) const { return n >= 2; }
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
        const State& s, const Move& m) const {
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
#ifdef AHC_VERIFY
        auto check = s;
        apply_move(check, m);
        apply_move(check, m);
        assert(check == s);  // 交換に限り、同じ手を 2 回適用すると元に戻る
#endif
        return delta;
    }
    void apply_move(State& s, const Move& m) const {
        std::swap(s[m.i], s[m.j]);  // キャッシュを持つ問題ではここで更新
    }
};

// ===== 探索部（ここから下はそのまま） =====
// 最初の 31 件までの悪化量を小さい順に保持。追加の候補生成・評価はしない。
struct Cooling {
    std::vector<double> losses;
    std::exponential_distribution<double> exponential{1.0};

    bool accept(double delta, double progress, std::mt19937_64& rng) {
        if (!std::isfinite(delta)) return false;
        if (delta >= 0) return true;  // 同点でも動く。悪化がなければ温度は不要
        const double loss = -delta;
        double scale = LOSS_SCALE;
        if (scale <= 0) {
            if (losses.size() < 31)
                losses.insert(std::lower_bound(losses.begin(), losses.end(), loss), loss);
            scale = losses[(losses.size() - 1) / 2];  // 1 件目から暫定中央値を使う
        }
        // 温度を代表値の 2 倍から 0.02 倍へ。悪化の採用確率は exp(-loss / 温度)。
        return loss / scale < 2.0 * std::pow(0.01, progress) * exponential(rng);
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
    Cooling cooling;
    long long steps = 0, evaluated = 0, accepted = 0;
    while (p.can_search(current)) {
        double progress;
        if (limit >= 0) {
            if (steps >= limit) break;
            progress = double(steps) / std::max(1LL, limit - 1);
        } else {
            const double ms = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
            if (ms >= TIME_LIMIT_MS) break;
            progress = ms / std::max(1, TIME_LIMIT_MS);
        }
        ++steps;
        auto move = p.propose_move(current, rng, progress);
        if (!move) continue;
        auto delta = p.evaluate_move(current, *move);
        if (!delta) continue;
        ++evaluated;
#ifdef AHC_VERIFY
        auto check = current;
        p.apply_move(check, *move);
        assert(p.full_score(check) == score + *delta);  // 実数なら許容誤差を設ける
#endif
        if (!cooling.accept(*delta, progress, rng)) continue;
        p.apply_move(current, *move);
        score += *delta;
        ++accepted;
        if (score > best_score) {
            best_score = score;
            best = current;
        }
    }
    p.print_answer(best);
    std::cerr << "steps=" << steps << " evaluated=" << evaluated
              << " accepted=" << accepted << " best_score=" << best_score << '\n';
}
