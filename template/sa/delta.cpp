// AHC_SOURCE: template/sa/delta.cpp
// Source: https://github.com/tokotoko7777/ahc-workspace/blob/docs/ahc-search-skeletons/template/sa/delta.cpp
// 差分評価の焼きなまし。全文を main.cpp に貼り、問題部の TODO を埋める。
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <optional>
#include <random>
#include <string>
#include <utility>
#include <vector>

constexpr int TIME_LIMIT_MS = 1800;  // 2 秒制の例。入出力・重い 1 手に余裕を取る
constexpr std::uint64_t SEED = 0;
constexpr double LOSS_SCALE = 0;  // 0 で自動。正の値なら代表的な悪化量を固定

// ===== 問題部 =====
#error "Problem 未設定。番号付き TODO を実装してから、この #error を削除してください。"
struct Problem {
    // TODO 1 変わらない入力はここへ。State には出力できる完成解を入れる。
    using Score = long long;  // 大きいほど良い。最小化なら -コスト。差も収まる型で。
    struct State { /* 解と差分更新用の情報 */ };
    struct Move { /* 1 回の変更に必要な情報 */ };
    bool read_input();  // 標準入力を読み、前計算する。読めたら true。

    // TODO 2 時間切れでもそのまま出力できる合法な解を作る。
    State make_initial_state() const;
    // TODO 3 完成解全体を採点する。最良解の比較にも使う。
    Score full_score(const State& s) const;

    // TODO 4 変更を 1 つ提案。今回だけ見送るなら std::nullopt。
    std::optional<Move> propose_move(
        const State& s, std::mt19937_64& rng, double progress) const;  // 進捗 0～1
    bool can_search(const State&) const { return true; }  // 手が尽きたら false にする
    // TODO 5 s を変えず、新得点 - 旧得点を返す。不合法なら std::nullopt。
    std::optional<Score> evaluate_move(const State& s, const Move& move) const;
    // TODO 6 採用時だけ変更を反映する。キャッシュも一緒に更新する。
    void apply_move(State& s, const Move& move) const;

    // TODO 7 最良解だけを指定の形式で標準出力に書く。
    void print_answer(const State& best) const;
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
