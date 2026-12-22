// AHC_SOURCE: template/beam/action.cpp
// Source: https://github.com/tokotoko7777/ahc-workspace/blob/docs/ahc-library-copy-parts/template/beam/action.cpp
// Action ビーム。全文を main.cpp に貼り、定数と Problem を変更する。
// 例: N (0..60) と N 組の x y。全点を一度ずつ訪れる順番 (0 始まり) を出力。
#include <algorithm>
#include <bit>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <numeric>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

constexpr int TIME_LIMIT_MS = 1800;  // 2 秒なら選抜・復元・出力の余裕を取る
constexpr int BEAM_WIDTH = 64;
constexpr bool DEDUP = true;  // 同じ Key にまとめてよいか不明なら false

struct Problem {
    using Score = long long;  // 最大化。距離最小化なら -距離で統一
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
        return -std::abs(1LL * x[a] - x[b]) - std::abs(1LL * y[a] - y[b]);
    }
    State make_initial_state() const { return {}; }
    std::vector<Action> make_fallback() const {
        std::vector<Action> order(n);
        std::iota(order.begin(), order.end(), 0);
        return order;  // 必ず合法な完成手順
    }
    void print_answer(const std::vector<Action>& order) const {
        for (int i = 0; i < n; ++i) std::cout << (i ? " " : "") << order[i];
        std::cout << '\n';
    }

    std::vector<Action> generate_actions(const State& s) const {
        std::vector<Action> actions;
        for (int a = 0; a < n; ++a)
            if (!(s.key.used & (1ULL << a))) actions.push_back(a);
        return actions;
    }
    Key key_after(const State& s, Action a) const { return {s.key.used | (1ULL << a), a}; }
    Score evaluate_action(const State& s, Action a) const {
        return s.score + (s.key.last < 0 ? 0 : edge(s.key.last, a));
    }
    void apply_action(State& s, Action a) const {
        s.score = evaluate_action(s, a);
        s.key = key_after(s, a);
    }
    bool is_complete(const Key& k) const { return std::popcount(k.used) == n; }
    Score rank_score(const Key&, Score score) const { return score; }  // 順位用。先読みを足せる
    Score final_score(const Key&, Score score) const { return score; }  // 完成時の本当の得点
};

// 以下は探索。引数なしで時間制、ローカルでは第 1 引数で最大深さ、第 2 引数で幅を指定。
int main(int argc, char** argv) {
    using Clock = std::chrono::steady_clock;
    const auto deadline = Clock::now() + std::chrono::milliseconds(TIME_LIMIT_MS);
    const int limit = argc > 1 ? std::stoi(argv[1]) : -1;
    const int width = argc > 2 ? std::stoi(argv[2]) : BEAM_WIDTH;
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    Problem p;
    if (!p.read_input()) return 1;
    int depth = 0;
    auto stop = [&] { return limit >= 0 ? depth >= limit : Clock::now() >= deadline; };
    using Action = Problem::Action;
    using Score = Problem::Score;
    struct Node { Problem::State state; int id; };
    struct Trace { int parent; Action action; };
    struct Candidate {
        int parent;  // 現在の beam 内の添字。履歴の ID とは別
        Action action;
        Score score, rank;
        long long serial;
    };

    auto best = p.make_fallback();
    auto fallback = p.make_initial_state();
    for (Action a : best) p.apply_action(fallback, a);
    Score best_score = p.final_score(fallback.key, fallback.score);
    std::vector<Trace> history;
    int best_id = -1;
    std::vector<Node> beam{{p.make_initial_state(), -1}};
    const auto& root = beam.front().state;
    if (p.is_complete(root.key)) {
        if (auto score = p.final_score(root.key, root.score); score > best_score) {
            best.clear();
            best_score = score;
        }
        beam.clear();
    }

    long long generated = 0, duplicates = 0, kept = 0;
    while (!beam.empty() && width > 0 && !stop()) {
        std::vector<Candidate> pool;
        std::unordered_map<Problem::Key, std::size_t, Problem::Hash> index;
        for (int i = 0; i < int(beam.size()) && !stop(); ++i) {
            const auto& s = beam[i].state;
            for (Action a : p.generate_actions(s)) {
                if (stop()) break;
                ++generated;
                auto key = p.key_after(s, a);
                auto score = p.evaluate_action(s, a);
                if (p.is_complete(key)) {  // 完成解は選抜前に必ず比較
                    auto value = p.final_score(key, score);
                    if (value > best_score) {
                        best_score = value;
                        best_id = int(history.size());
                        history.push_back({beam[i].id, a});
                    }
                    continue;
                }
                Candidate c{i, a, score, p.rank_score(key, score), generated};
                if (DEDUP) {
                    auto [it, inserted] = index.emplace(key, pool.size());
                    if (!inserted) {
                        ++duplicates;
                        auto& old = pool[it->second];
                        if (score > old.score) old = c;  // 同点なら先着を残す
                        continue;
                    }
                }
                pool.push_back(c);
            }
        }
        if (stop()) break;
        const int count = std::min(width, int(pool.size()));
        std::partial_sort(pool.begin(), pool.begin() + count, pool.end(),
                          [](const Candidate& a, const Candidate& b) {
            return a.rank != b.rank ? a.rank > b.rank : a.serial < b.serial;
        });
        std::vector<Node> next;
        next.reserve(count);
        for (int i = 0; i < count && !stop(); ++i) {
            const auto& c = pool[i];
            const auto& parent = beam[c.parent];
            next.push_back({parent.state, int(history.size())});  // 選抜後だけ State をコピー
            p.apply_action(next.back().state, c.action);
            history.push_back({parent.id, c.action});
        }
        if (int(next.size()) != count) break;
        kept += count;
        beam = std::move(next);
        ++depth;
    }
    if (best_id != -1) {  // 改善した完成解がある時だけ、親 ID を逆にたどる
        best.clear();
        for (int id = best_id; id != -1; id = history[id].parent)
            best.push_back(history[id].action);
        std::reverse(best.begin(), best.end());
    }
    p.print_answer(best);
    std::cerr << "depth=" << depth << " generated=" << generated << " kept=" << kept
              << " duplicates=" << duplicates << " best_score=" << best_score << '\n';
}
