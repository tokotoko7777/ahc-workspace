// AHC_SOURCE: template/beam/action.cpp
// Source: https://github.com/tokotoko7777/ahc-workspace/blob/docs/ahc-search-skeletons/template/beam/action.cpp
// 親 ID で復元するビーム。全文を main.cpp に貼り、問題部の TODO を埋める。
#include <algorithm>
#include <cassert>
#include <chrono>
#include <functional>
#include <iostream>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

constexpr int TIME_LIMIT_MS = 1800;  // 2 秒制の例。入出力・重い 1 手に余裕を取る
constexpr int BEAM_WIDTH = 64;  // 1 層に残す途中状態の上限
constexpr bool MAXIMIZE = true;  // true なら大きい値、false なら小さい値を優先
constexpr bool PRINT_PARTIAL = true;  // 完成解がないときに途中の手順を出力する
constexpr bool DEDUP = true;  // 同値を保証できる候補だけ鍵を渡す

// ===== 問題部 =====
#error "Problem 未設定。番号付き TODO を実装してから、この #error を削除してください。"
struct Problem {
    // TODO 1 固定入力はここへ。State は途中状態、Action は出力まで復元できる 1 手。
    using Score = long long;  // 得点や距離をそのまま使う
    using Rank = Score;
    struct State { /* 状態。出力用の手順は探索側が保持する */ };
    struct Action { /* 1 手の情報 */ };
    bool read_input();  // 標準入力を読み、前計算する。読めたら true。

    // TODO 2 構築の出発点を用意する。
    State make_initial_state() const;
    // 任意。完成した予備解があるときだけ追加する。
    // std::vector<Action> make_fallback() const;

    // TODO 3 完成なら正式な得点（0 も有効）、未完成なら std::nullopt。
    std::optional<Score> final_score(const State& s) const;

    // TODO 4 合法手を列挙する。手が尽きたら空。順序が同点時の優先順。
    std::vector<Action> generate_actions(const State& s) const;
    // TODO 5 親を変更せずに 1 手先を評価。途中なら {順位値}、完成なら {0, 正式な得点}。
    // 探索は戻り値の第 2 項で完成を判定。-DAHC_VERIFY で実際の子と照合できる。
    // 任意で {順位値, std::nullopt, std::pair{鍵, 累積得点}}。鍵が等しければ
    // 以後の合法手と追加得点がすべて同じ場合に限る。ハッシュ値だけを鍵にしない。
    using Key = std::string;  // 未使用ならこのまま。変更時は == と Hash を用意
    using Hash = std::hash<Key>;
    struct Evaluation {
        Rank rank;  // 途中の子の順位値
        std::optional<Score> final_score = std::nullopt;  // 完成時だけ正式な得点
        std::optional<std::pair<Key, Score>> merge = std::nullopt;  // 同値な鍵と累積得点
    };
    Evaluation evaluate_action(const State& s, const Action& a) const;
    // TODO 6 選抜後の子と予備手順の再生に使用。上の評価と同じ遷移を適用する。
    void apply_action(State& s, const Action& a) const;
    // TODO 7 解を出力。PRINT_PARTIAL が true なら途中の手順（0 手を含む）も受け取る。
    void print_answer(const std::vector<Action>& best) const;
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
    std::vector<Problem::Action> answer;
    std::optional<Problem::Score> score;  // 完成得点。未完成なら std::nullopt
    int depth;
    long long generated, kept, duplicates;
};

// 明示した予備解が未完成のときだけ、結果全体を std::nullopt にする。
template<class P>
std::optional<BeamResult> beam_search(P& p, const BeamOptions& options = {}) {
    const int width = options.width;
    int depth = 0;
    auto stop = [&] { return options.stop(depth); };
    using Action = Problem::Action;
    using Score = Problem::Score;
    struct Node { Problem::State state; int id; };
    struct Trace { int parent; Action action; };
    struct Candidate {
        int parent;  // 現在の beam 内の添字。履歴の ID とは別
        Action action;
        Problem::Rank rank;
        long long serial;
    };
    auto better = [](const Candidate& a, const Candidate& b) {
        return a.rank != b.rank ? better_score(a.rank, b.rank) : a.serial < b.serial;
    };

    std::vector<Action> best;
    std::optional<Score> best_score;
    if constexpr (requires { p.make_fallback(); }) {
        best = p.make_fallback();
        auto fallback = p.make_initial_state();
        for (const auto& a : best) p.apply_action(fallback, a);
        best_score = p.final_score(fallback);
        if (!best_score) return std::nullopt;
    }
    std::vector<Trace> history;
    std::optional<Trace> last;
    std::vector<Node> beam;
    auto root = p.make_initial_state();
    if (auto value = p.final_score(root)) {
        if (!best_score || better_score(*value, *best_score)) {
            best.clear();
            best_score = value;
        }
    } else {
        beam.push_back({std::move(root), -1});
    }

    long long generated = 0, duplicates = 0, kept = 0;
    while (!beam.empty() && width > 0 && !stop()) {
        std::vector<Candidate> pool;
        struct Slot { std::size_t pos; Score score; };
        std::unordered_map<Problem::Key, Slot, Problem::Hash> index;
        for (int i = 0; i < int(beam.size()) && !stop(); ++i) {
            const auto& s = beam[i].state;
            for (auto& a : p.generate_actions(s)) {
                if (stop()) break;
                ++generated;
                auto e = p.evaluate_action(s, a);
#ifdef AHC_VERIFY
                {  // 候補の完成判定を、実際に 1 手進めた状態と照合
                    auto child = s;
                    p.apply_action(child, a);
                    assert(e.final_score == p.final_score(child));
                }
#endif
                if (e.final_score) {  // 完成したら絞り込み前に比較
                    if (!best_score || better_score(*e.final_score, *best_score)) {
                        best_score = e.final_score;
                        last = Trace{beam[i].id, std::move(a)};
                    }
                    continue;
                }
                Candidate c{i, std::move(a), e.rank, generated};
                if (DEDUP && e.merge) {
                    auto& [key, score] = *e.merge;
                    auto [it, added] = index.try_emplace(std::move(key), Slot{pool.size(), score});
                    if (!added) {
                        ++duplicates;
                        auto& old = it->second;
                        if (better_score(score, old.score)) {  // 累積得点で比較。同点は先着
                            old.score = score;
                            pool[old.pos] = std::move(c);
                        }
                        continue;
                    }
                }
                pool.push_back(std::move(c));
            }
        }
        if (stop()) break;
        if (pool.empty() && !best_score) break;  // 行き止まりでも直前の層を残す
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
            next.push_back({parent.state, int(history.size())});  // 選抜後だけ State をコピー
            p.apply_action(next.back().state, c.action);
            history.push_back({parent.id, std::move(c.action)});
        }
        if (int(next.size()) != count) break;
        kept += count;
        beam = std::move(next);
        ++depth;
    }
    // 完成手順、または最後に選抜した層の首位を 1 回だけ復元する。
    if (last || !best_score) {
        std::vector<Action> path;
        if (last) path.push_back(std::move(last->action));
        int id = last ? last->parent : beam.front().id;
        for (; id != -1; id = history[id].parent)
            path.push_back(std::move(history[id].action));
        std::reverse(path.begin(), path.end());
        best = std::move(path);
    }
    return BeamResult{std::move(best), best_score, depth, generated, kept, duplicates};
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
    if (!result->score && !PRINT_PARTIAL) {
        std::cerr << "no complete solution found, depth=" << result->depth
                  << " generated=" << result->generated << '\n';
        return 1;
    }
    p.print_answer(result->answer);
    std::cerr << "depth=" << result->depth << " generated=" << result->generated
              << " kept=" << result->kept << " duplicates=" << result->duplicates
              << " best_score=";
    if (result->score) std::cerr << *result->score << '\n';
    else std::cerr << "partial\n";
    return 0;
}

int main(int argc, char** argv) {
    return solve(argc, argv);
}
