// AHC_SOURCE: examples/route/beam/action.cpp
// Source: https://github.com/tokotoko7777/ahc-workspace/blob/docs/ahc-search-skeletons/examples/route/beam/action.cpp
// 親 ID で復元するビーム。経路の完成例。入力と出力は examples/route/README.md を参照。
#include <algorithm>
#include <bit>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <numeric>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

constexpr int TIME_LIMIT_MS = 1800;  // 2 秒制の例。入出力・重い 1 手に余裕を取る
constexpr int BEAM_WIDTH = 64;  // 1 層に残す途中状態の上限
constexpr bool MAXIMIZE = false;  // true なら大きい値、false なら小さい値を優先
constexpr bool PRINT_PARTIAL = true;  // 完成解がないときに途中の手順を出力する
constexpr bool DEDUP = true;  // 同値を保証できる候補だけ鍵を渡す

// ===== 問題部 =====
struct Problem {
    using Score = long long;  // 得点や距離をそのまま使う
    using Rank = Score;
    using Action = int;  // 次に訪れる点
    // 同じ層の (訪問集合, 末尾) が一致すれば、その後の合法手と追加得点が同じ。
    struct Key {
        std::uint64_t used = 0;
        int last = -1;
        bool operator==(const Key&) const = default;
    };
    struct Hash {
        std::size_t operator()(const Key& k) const {
#ifdef AHC_FORCE_COLLISION
            (void)k;
            return 0;  // 検証用。衝突しても Key の比較で区別する
#else
            return std::hash<std::uint64_t>{}(k.used ^ (0x9e3779b97f4a7c15ULL * (k.last + 1)));
#endif
        }
    };
    struct State {
        Key key;
        Score score = 0;  // 大きな盤面・キャッシュを持つ場合はここに追加
    };
    int n = 0;
    std::vector<int> x, y;

    bool read_input() {
        if (!(std::cin >> n) || n < 0 || n > 60) return false;
        x.resize(n);
        y.resize(n);
        for (int i = 0; i < n; ++i) std::cin >> x[i] >> y[i];
        return bool(std::cin);
    }
    Score edge(int a, int b) const {
        return std::abs(1LL * x[a] - x[b]) + std::abs(1LL * y[a] - y[b]);
    }
    State make_initial_state() const { return {}; }
    std::vector<Action> make_fallback() const {
        std::vector<Action> order(n);
        std::iota(order.begin(), order.end(), 0);
        return order;  // 必ず合法な完成手順
    }
    void print_answer(const std::vector<Action>& order) const {
        for (int i = 0; i < int(order.size()); ++i) std::cout << (i ? " " : "") << order[i];
        std::cout << '\n';
    }

    std::vector<Action> generate_actions(const State& s) const {
        std::vector<Action> actions;
        for (int a = 0; a < n; ++a)
            if (!(s.key.used & (1ULL << a))) actions.push_back(a);
        return actions;
    }
    struct Evaluation {
        Rank rank;  // 途中の子の順位値
        std::optional<Score> final_score = std::nullopt;  // 完成時だけ正式な得点
        std::optional<std::pair<Key, Score>> merge = std::nullopt;  // 同値な鍵と累積得点
    };
    std::optional<Score> final_score(const State& s) const {
        if (std::popcount(s.key.used) != n) return std::nullopt;
        return s.score;
    }
    void apply_action(State& s, Action a) const {
        if (s.key.last >= 0) s.score += edge(s.key.last, a);
        s.key = {s.key.used | (1ULL << a), a};
    }
    Evaluation evaluate_action(const State& s, Action a) const {
        Key key{s.key.used | (1ULL << a), a};
        Score score = s.score + (s.key.last < 0 ? 0 : edge(s.key.last, a));
        if (std::popcount(key.used) == n) return {0, score};
        return {score, std::nullopt, std::pair{key, score}};
    }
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
