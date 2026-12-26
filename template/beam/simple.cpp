// AHC_SOURCE: template/beam/simple.cpp
// Source: https://github.com/tokotoko7777/ahc-workspace/blob/docs/ahc-search-skeletons/template/beam/simple.cpp
// 基本ビーム。全文を main.cpp に貼り、問題部の TODO を埋める。
#include <algorithm>
#include <chrono>
#include <iostream>
#include <optional>
#include <string>
#include <utility>
#include <vector>

constexpr int TIME_LIMIT_MS = 1800;  // 2 秒制の例。入出力・重い 1 手に余裕を取る
constexpr int BEAM_WIDTH = 64;  // 1 層に残す途中状態の上限
constexpr bool MAXIMIZE = true;  // true なら大きい値、false なら小さい値を優先

// ===== 問題部 =====
#error "Problem 未設定。番号付き TODO を実装してから、この #error を削除してください。"
struct Problem {
    // TODO 1 固定入力はここへ。State には途中の状態と出力に必要な情報を入れる。
    using Score = long long;  // 得点や距離をそのまま使う
    using Rank = Score;       // 途中の順位値
    struct State { /* 部分解または完成解 */ };
    bool read_input();  // 標準入力を読み、前計算する。読めたら true。

    // TODO 2 構築の出発点と、時間切れでも出せる合法な完成解を別々に用意する。
    State make_initial_state() const;
    State make_fallback() const;
    // TODO 3 完成なら正式な得点（0 も有効）、未完成なら std::nullopt。
    std::optional<Score> final_score(const State& s) const;

    // TODO 4 合法な子だけを列挙する。手が尽きたら空。順序が同点時の優先順。
    std::vector<State> generate_children(const State& parent) const;
    // TODO 5 途中の子を幅で絞るための評価。親との差分でなく子の順位値を返す。
    Rank rank_score(const State& child) const;
    // TODO 6 最良の完成解だけを指定形式で標準出力に書く。
    void print_answer(const State& best) const;
};

// ===== 探索部（ここから下はそのまま） =====

// 符号を反転せず、指定された向きで比較する。
constexpr bool better_score(const auto& a, const auto& b) {
    return MAXIMIZE ? b < a : a < b;
}

struct BeamOptions {
    int limit = -1;  // 0 以上なら時計を使わず、この層数まで展開する
    int width = BEAM_WIDTH;
    using Clock = std::chrono::steady_clock;
    Clock::time_point deadline = Clock::now() + std::chrono::milliseconds(TIME_LIMIT_MS);
    bool stop(int depth) const { return limit >= 0 ? depth >= limit : Clock::now() >= deadline; }
};

struct BeamResult {
    Problem::State answer;
    Problem::Score score;
    int depth;
    long long generated, kept;
};

std::optional<BeamResult> beam_search(Problem& p, const BeamOptions& options = {}) {
    const int width = options.width;
    int depth = 0;
    auto stop = [&] { return options.stop(depth); };
    using State = Problem::State;
    auto best = p.make_fallback();
    auto best_score = p.final_score(best);
    if (!best_score) return std::nullopt;
    std::vector<State> beam;
    auto save = [&](const State& s) {
        auto value = p.final_score(s);
        if (!value) return false;
        if (better_score(*value, *best_score)) {
            best = s;
            best_score = value;
        }
        return true;
    };
    auto root = p.make_initial_state();
    if (!save(root)) beam.push_back(std::move(root));

    struct Candidate { Problem::Rank rank; long long serial; State state; };
    auto better = [](const Candidate& a, const Candidate& b) {
        return a.rank != b.rank ? better_score(a.rank, b.rank) : a.serial < b.serial;
    };
    long long generated = 0, kept = 0;
    while (!beam.empty() && width > 0 && !stop()) {
        std::vector<Candidate> top;
        for (const auto& parent : beam) {
            if (stop()) break;
            for (auto& child : p.generate_children(parent)) {
                if (stop()) break;
                ++generated;
                if (save(child)) continue;  // 完成候補は順位にかかわらず比較
                Candidate c{p.rank_score(child), generated, std::move(child)};
                if (int(top.size()) == width) {  // 先頭は残した中で最も弱い候補
                    if (!better(c, top.front())) continue;
                    std::pop_heap(top.begin(), top.end(), better);
                    top.pop_back();
                }
                top.push_back(std::move(c));
                std::push_heap(top.begin(), top.end(), better);
            }
        }
        if (stop()) break;
        std::sort_heap(top.begin(), top.end(), better);
        beam.clear();
        for (auto& c : top) beam.push_back(std::move(c.state));
        kept += beam.size();
        ++depth;
    }
    return BeamResult{std::move(best), *best_score, depth, generated, kept};
}

// 引数なしで時間制。ローカルでは ./solver 20 64 で最大 20 層、幅 64。
int solve(int argc, char** argv) {
    BeamOptions options;  // 入力時間も計測に含める
    if (argc > 1) options.limit = std::stoi(argv[1]);
    if (argc > 2) options.width = std::stoi(argv[2]);
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    Problem p;
    if (!p.read_input()) return 1;
    auto result = beam_search(p, options);
    if (!result) {
        std::cerr << "make_fallback() が未完成です\n";
        return 1;
    }
    p.print_answer(result->answer);
    std::cerr << "depth=" << result->depth << " generated=" << result->generated
              << " kept=" << result->kept
              << " best_score=" << result->score << '\n';
    return 0;
}

int main(int argc, char** argv) {
    return solve(argc, argv);
}
