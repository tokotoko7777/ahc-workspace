// AHC_SOURCE: template/beam/action.cpp
// Source: https://github.com/tokotoko7777/ahc-workspace/blob/docs/ahc-search-skeletons/template/beam/action.cpp
// 親 ID で復元するビーム。全文を main.cpp に貼り、問題部の TODO を埋める。
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <functional>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

// 親 ID 版。書き方と共通例は template/beam/README.md。探索部と main は変更不要。
constexpr int TIME_LIMIT_MS = 1800;  // 2 秒制の例。入出力・重い 1 手に余裕を取る
constexpr int BEAM_WIDTH = 64;  // 1 層に残す状態の上限
constexpr bool MAXIMIZE = true;  // 得点を最大化するなら true、手数や距離を最小化するなら false
constexpr bool PRINT_PARTIAL = true;  // 提出できる手順が見つからなければ途中の手順を出力

// ===== 問題部 =====
#error "Problem 未設定。TODO ①〜⑤ を確認したら、この #error を消してください。"
struct Problem {
    // TODO ① 入力と初期状態。固定の入力はここ、手を進めて変わる値は State に置く。
    using Score = long long;
    struct State { /* 例　位置、経過ターン、累積点 */ };
    struct Move { /* コピー可能な 1 手。行き先などの指示と巻き戻し用の退避値 */ };
    bool read_input();  // 入力を読めたら true
    State make_initial_state() const;

    // TODO ② 出力。手順は先頭から渡る。0 手や途中の手順も実際の長さで出力する。
    void print_answer(const std::vector<Move>& moves) const;
    // 任意。完成した予備解があるときだけ、正式得点と手順を返す関数を追加する。
    // std::pair<Score, std::vector<Move>> make_fallback() const;

    // TODO ③ 遷移。この枝を終えるときは空を返す。例　上限 T なら turn >= T で空。
    std::vector<Move> generate_moves(const State& s) const;
    void apply_move(State& s, Move& m) const;  // ターンや得点もここで更新
    // 任意。実装すると、候補ごとの盤面コピーを 1 手の適用と巻き戻しに置き換える。
    // void revert_move(State& s, const Move& m) const;

    // TODO ④ 選抜と提出。evaluate は次の層に残すための順位値（例　残り距離）。
    // final_score は今の手順を提出できれば正式得点、できなければ std::nullopt。
    // 例　最短なら到達時だけターン数、T ターン以内なら毎回の得点。保存後も探索は続く。
    Score evaluate(const State& s) const;
    std::optional<Score> final_score(const State& s) const;

    // TODO ⑤ 任意。省略時は重複排除なし。今後の合法手と追加点が同じで、同じ鍵の
    // 順位と累積点の優劣が一致するときだけ有効にする。ハッシュ値単独は使わない。
    static constexpr bool DEDUP = false;
    using Key = std::uint64_t;
    Key make_key(const State& s) const;  // false なら定義不要

    // 任意の高速化。適用前に子の「順位値・提出得点・鍵」を直接計算できる場合だけ追加。
    // std::tuple<Score, std::optional<Score>, Key> evaluate_move(const State&, const Move&) const;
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
    int layers = 0;
    long long evaluated = 0;
    long long kept = 0;
    long long duplicates = 0;
};

// ⑤ を省略した場合も、問題側でダミーの鍵を用意せずに使える。
template<class P> struct BeamKeys {
    static constexpr bool enabled = false;
    using Key = std::uint64_t;
};
template<class P> requires P::DEDUP
struct BeamKeys<P> {
    static constexpr bool enabled = true;
    using Key = typename P::Key;
};

// make_fallback を省略したときは初期状態から探索する。
template<class P>
BeamResult initial_result(P& p) {
    if constexpr (requires { p.make_fallback(); }) {
        auto [score, answer] = p.make_fallback();
        auto check = p.make_initial_state();
        for (auto& move : answer) p.apply_move(check, move);
        if (p.final_score(check) != score)
            throw std::invalid_argument("make_fallback() の手順が未完成か得点が一致しません");
        return {std::move(answer), score};
    } else {
        return {};
    }
}

// 順位値、提出得点、重複判定の鍵をまとめて取得。選抜まで子の盤面は保持しない。
template<class P>
auto preview(P& p, typename P::State& state, typename P::Move& move) {
    using Info = std::tuple<typename P::Score, std::optional<typename P::Score>, typename BeamKeys<P>::Key>;
    [[maybe_unused]] auto inspect = [&](const auto& child) -> Info {
        if constexpr (BeamKeys<P>::enabled) return {p.evaluate(child), p.final_score(child), p.make_key(child)};
        else return {p.evaluate(child), p.final_score(child), {}};
    };
    if constexpr (requires { p.evaluate_move(std::as_const(state), std::as_const(move)); }) {
        auto info = p.evaluate_move(std::as_const(state), std::as_const(move));
#ifdef AHC_VERIFY
        auto check = state;
        auto action = move;
        p.apply_move(check, action);
        auto expected = inspect(check);
        assert(std::get<0>(info) == std::get<0>(expected));
        assert(std::get<1>(info) == std::get<1>(expected));
        if constexpr (BeamKeys<P>::enabled) assert(std::get<2>(info) == std::get<2>(expected));
#endif
        return info;
    } else if constexpr (requires { p.revert_move(state, move); }) {
        p.apply_move(state, move);
        auto info = inspect(state);
        p.revert_move(state, move);
        return info;
    } else {
        auto child = state;
        p.apply_move(child, move);
        return inspect(child);
    }
}

template<class P>
BeamResult beam_search(P& p, const BeamOptions& options = {}) {
    using Move = typename P::Move;
    using Score = typename P::Score;
    struct Node { typename P::State state; int id; };
    struct Trace { int parent; Move move; };
    struct Candidate {
        int parent;  // 現在の beam 内の添字。履歴の ID とは別
        Move move;
        Score rank;
        long long serial;
    };
    auto better = [](const Candidate& a, const Candidate& b) {
        return a.rank != b.rank ? better_score(a.rank, b.rank) : a.serial < b.serial;
    };

    auto result = initial_result(p);
    auto& [answer, best, layers, evaluated, kept, duplicates] = result;
    auto stop = [&] { return options.stop(layers); };
    std::vector<Trace> history;
    std::optional<Trace> last;
    std::vector<Node> beam;
    beam.push_back({p.make_initial_state(), -1});
    if (auto score = p.final_score(beam.front().state); score && (!best || better_score(*score, *best))) {
        best = score;
        answer.clear();
    }

    const int width = options.width;
    while (width > 0 && !stop()) {
        std::vector<Candidate> pool;
        std::unordered_map<typename BeamKeys<P>::Key, std::size_t> index;
        for (int i = 0; i < int(beam.size()) && !stop(); ++i) {
            auto& parent = beam[i];
            for (auto move : p.generate_moves(parent.state)) {
                if (stop()) break;
                auto [rank, score, key] = preview(p, parent.state, move);
                ++evaluated;
                // 改善時だけ末尾の 1 手をコピー。選抜にも同じ手を回す。
                if (score && (!best || better_score(*score, *best))) {
                    best = score;
                    last = Trace{parent.id, move};
                }
                Candidate c{i, std::move(move), rank, evaluated};
                if constexpr (BeamKeys<P>::enabled) {
                    auto [it, added] = index.try_emplace(std::move(key), pool.size());
                    if (!added) {
                        ++duplicates;
                        auto& old = pool[it->second];
                        if (better(c, old)) old = std::move(c);
                        continue;
                    }
                }
                pool.push_back(std::move(c));
            }
        }
        if (stop() || pool.empty()) break;
        const int count = std::min(width, int(pool.size()));
        auto cut = pool.begin() + count;
        if (cut != pool.end()) std::nth_element(pool.begin(), cut, pool.end(), better);
        if (stop()) break;
        std::sort(pool.begin(), cut, better);
        std::vector<Node> next;
        next.reserve(count);
        for (int i = 0; i < count && !stop(); ++i) {
            auto& c = pool[i];
            const auto& parent = beam[c.parent];
            next.push_back({parent.state, int(history.size())});
            p.apply_move(next.back().state, c.move);
            history.push_back({parent.id, std::move(c.move)});
        }
        if (int(next.size()) != count) break;
        kept += count;
        beam = std::move(next);
        ++layers;
    }
    // 最良手順、または最後に選抜した層の首位を 1 回だけ復元する。
    if (last || !best) {
        answer.clear();
        if (last) answer.push_back(std::move(last->move));
        int id = last ? last->parent : beam.front().id;
        for (; id != -1; id = history[id].parent)
            answer.push_back(std::move(history[id].move));
        std::reverse(answer.begin(), answer.end());
    }
    return result;
}

// 引数なしで時間制。ローカルでは ./solver 20 64 で最大 20 層、幅 64。
int solve(int argc, char** argv) try {
    BeamOptions options;  // 入力時間も計測に含める
    if (argc > 1) options.limit = std::stoi(argv[1]);
    if (argc > 2) options.width = std::stoi(argv[2]);
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    Problem p;
    if (!p.read_input()) return 0;
    auto result = beam_search(p, options);
    if (!result.score && !PRINT_PARTIAL) {
        std::cerr << "no complete solution found, depth=" << result.layers
                  << " generated=" << result.evaluated << '\n';
        return 1;
    }
    p.print_answer(result.answer);
    std::cerr << "depth=" << result.layers << " generated=" << result.evaluated
              << " kept=" << result.kept << " duplicates=" << result.duplicates
              << " best_score=";
    if (result.score) std::cerr << *result.score << '\n';
    else std::cerr << "partial\n";
    return 0;
} catch (const std::invalid_argument& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

int main(int argc, char** argv) {
    return solve(argc, argv);
}
