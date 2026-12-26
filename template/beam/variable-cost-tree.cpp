// AHC_SOURCE: template/beam/variable-cost-tree.cpp
// Source: https://github.com/tokotoko7777/ahc-workspace/blob/fbfbe26165951da3b97c5783e8561213305c8fbe/template/beam/variable-cost-tree.cpp
// main.cpp に貼り、下のローカル include をヘッダ全文に置換。問題部だけ実装。
#include <chrono>
#include <cstdint>
#include <iostream>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "library/cost-tree-beam-search.hpp"

constexpr int TIME_LIMIT_MS = 1850;  // 入出力・重い 1 手・選抜に余裕を取る
constexpr int BEAM_WIDTH = 100;
constexpr bool MAXIMIZE = true;  // true なら大きい値、false なら小さい値を優先
constexpr bool PRINT_PARTIAL = true;  // 完成解がないときに途中の手順を出力する

// ===== 問題部 =====
#error "木上ビームの TODO ①〜⑤ を実装したら、この行を消してください"
struct Problem {
    using Score = long long;  // 得点や距離をそのまま使う
    // TODO ① 固定入力はここ、変わる盤面・累積点・補助情報は State に置く。
    struct State {};
    struct Move {};  // 行動、消費手数と巻き戻しに必要な値。出力に使うのでコピー可能に。
    bool read_input();  // 入力がなければ false
    State make_initial_state() const;
    int max_generation() const;  // 消費手数の上限（両端を含む 0..上限）

    // TODO ② 出力を実装。PRINT_PARTIAL が true なら途中の手順（0 手を含む）も受け取る。
    void print_answer(const std::vector<Move>& moves) const;
    // 任意。完成した予備解があるときだけ、得点と手順を返す関数を追加する。
    // std::pair<Score, std::vector<Move>> make_fallback() const;

    // TODO ③ 合法手を列挙（終端・手なしは空）。探索中に何度も往復する。
    std::vector<Move> generate_moves(const State&) const;
    int get_advance(const Move&) const;  // apply 前に読める正の手数。上限超過は除外
    void apply_move(State&, Move&) const;         // 変更前の値を Move に記録
    void revert_move(State&, const Move&) const;  // 累積点・補助情報も元どおりに

    // TODO ④ evaluate は子の順位値。final_score は完成なら得点、途中なら std::nullopt。
    // 値を返しても探索は続く。枝の終了は generate_moves で制御する。
    Score evaluate(const State&) const;
    std::optional<Score> final_score(const State&) const;

    // TODO ⑤ 初期値 false なら実装不要。同じ消費手数で将来の合法手と追加点が同じ、
    // かつ順位の優劣が累積点と一致する場合だけ true。ハッシュ単独は不可。
    static constexpr bool DEDUP = false;
    using Key = std::uint64_t;  // 一意な符号化か、== と std::hash のある完全な鍵
    Key make_key(const State&) const;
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
    std::vector<Problem::Move> answer;
    std::optional<Problem::Score> score;  // 完成得点。途中の手順なら std::nullopt
    int layers;
    long long evaluated;
};

// make_fallback がなければ、完成解なしで探索を始める。
template<class P>
BeamResult initial_result(P& p) {
    if constexpr (requires { p.make_fallback(); }) {
        auto [score, answer] = p.make_fallback();
        return {std::move(answer), score, 0, 0};
    } else {
        return {};
    }
}

BeamResult beam_search(Problem& p, const BeamOptions& options = {}) {
    auto result = initial_result(p);
    auto& [answer, best, layers, evaluated] = result;
    auto root = p.make_initial_state();
    if (auto score = p.final_score(root); score && (!best || better_score(*score, *best))) {
        best = *score;
        answer.clear();
    }
    if (options.width <= 0 || options.stop(0)) return result;
    const auto rank = p.evaluate(root);
    CostTreeBeamRunner<Problem, Problem::Key> beam(
        p, std::move(root), rank, options.width, p.max_generation(), MAXIMIZE);
    auto observe = [&](int parent, const Problem::Move& move,
                       const Problem::State& child, Problem::Score, int /* 到着世代 */) {
        ++evaluated;
        if (auto score = p.final_score(child); score && (!best || better_score(*score, *best))) {
            best = *score;
            beam.restore_candidate(parent, move, answer);
        }
    };
    auto stop = [&] { return options.stop(layers); };
    while (!stop()) {
        if constexpr (Problem::DEDUP) {
            if (!beam.step_with_key_and_observe(observe, stop)) break;
        } else {
            if (!beam.step_and_observe(observe, stop)) break;
        }
        ++layers;
    }
    // 未完成なら、選抜が終わった最後の層の首位をここで 1 回だけ復元する。
    if (!best) beam.restore(0, answer);
    return result;
}

// 引数なしで時間制。ローカルでは ./solver 20 64 で最大 20 層、幅 64。
int solve(int argc, char** argv) {
    BeamOptions options;  // 入力時間も計測に含める
    if (argc > 1) options.limit = std::stoi(argv[1]);
    if (argc > 2) options.width = std::stoi(argv[2]);
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    Problem p;
    if (!p.read_input()) return 0;
    auto result = beam_search(p, options);
    if (!result.score && !PRINT_PARTIAL) {
        std::cerr << "no complete solution found, layers=" << result.layers
                  << " evaluated=" << result.evaluated << '\n';
        return 1;
    }
    p.print_answer(result.answer);
    std::cerr << "layers=" << result.layers << " evaluated=" << result.evaluated << " best=";
    if (result.score) std::cerr << *result.score << '\n';
    else std::cerr << "partial\n";
    return 0;
}

int main(int argc, char** argv) {
    return solve(argc, argv);
}
