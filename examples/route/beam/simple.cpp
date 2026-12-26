// AHC_SOURCE: examples/route/beam/simple.cpp
// Source: https://github.com/tokotoko7777/ahc-workspace/blob/docs/ahc-search-skeletons/examples/route/beam/simple.cpp
// 基本ビーム。経路の完成例。入力と出力は examples/route/README.md を参照。
#include <algorithm>
#include <bit>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

constexpr int TIME_LIMIT_MS = 1800;  // 2 秒制の例。入出力・重い 1 手に余裕を取る
constexpr int BEAM_WIDTH = 64;  // 1 層に残す状態の上限
constexpr bool MAXIMIZE = false;  // 得点を最大化するなら true、手数や距離を最小化するなら false
constexpr bool PRINT_PARTIAL = true;  // 提出できる手順が見つからなければ途中の手順を出力

// ===== 問題部 =====
struct Problem {
    // ① 入力と初期状態。訪問集合と末尾だけで次の手が決まる。
    using Score = long long;
    struct Key {
        std::uint64_t used = 0;
        int last = -1;
        bool operator==(const Key&) const = default;
    };
    struct State {
        Key key;
        Score score = 0;
    };
    struct Move { int city; int prev = -1; };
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

    // ② 出力と任意の予備解。入力順に回れば全点を訪問できる。
    void print_answer(const std::vector<Move>& order) const {
        for (int i = 0; i < int(order.size()); ++i) std::cout << (i ? " " : "") << order[i].city;
        std::cout << '\n';
    }
    std::pair<Score, std::vector<Move>> make_fallback() const {
        auto s = make_initial_state();
        std::vector<Move> order;
        for (int i = 0; i < n; ++i) {
            order.push_back({i});
            apply_move(s, order.back());
        }
        return {s.score, std::move(order)};
    }

    // ③ 遷移。未訪問の点がなくなると空の手一覧を返す。
    std::vector<Move> generate_moves(const State& s) const {
        std::vector<Move> moves;
        for (int i = 0; i < n; ++i)
            if (!(s.key.used & (1ULL << i))) moves.push_back({i});
        return moves;
    }
    void apply_move(State& s, Move& m) const {
        m.prev = s.key.last;
        if (m.prev >= 0) s.score += edge(m.prev, m.city);
        s.key.used |= 1ULL << m.city;
        s.key.last = m.city;
    }
    void revert_move(State& s, const Move& m) const {
        s.key.last = m.prev;
        s.key.used &= ~(1ULL << m.city);
        if (m.prev >= 0) s.score -= edge(m.prev, m.city);
    }

    // ④ 選抜には累積距離を使う。全点を訪れたときだけ提出できる。
    Score evaluate(const State& s) const { return s.score; }
    std::optional<Score> final_score(const State& s) const {
        if (std::popcount(s.key.used) == n) return s.score;
        return std::nullopt;
    }

    // ⑤ 同じ層の (訪問集合, 末尾) が一致すれば、その後の合法手と追加距離が同じ。
    static constexpr bool DEDUP = false;
    Key make_key(const State& s) const { return s.key; }
};

template<> struct std::hash<Problem::Key> {
    std::size_t operator()(const Problem::Key& k) const {
#ifdef AHC_FORCE_COLLISION
        (void)k;
        return 0;  // 検証用。衝突しても Key の比較で区別する
#else
        return std::hash<std::uint64_t>{}(k.used ^ (0x9e3779b97f4a7c15ULL * (k.last + 1)));
#endif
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
    std::vector<Problem::Move> answer;
    std::optional<Problem::Score> score;  // 完成得点。途中の手順なら std::nullopt
    int layers = 0;
    long long evaluated = 0;
    long long kept = 0;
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

template<class P>
BeamResult beam_search(P& p, const BeamOptions& options = {}) {
    using State = typename P::State;
    using Move = typename P::Move;
    using Score = typename P::Score;
    struct Node { State state; std::vector<Move> path; };
    struct Candidate {
        Score rank;
        long long serial;
        const Node* parent;
        Move move;
        State state;
    };
    auto better = [](const Candidate& a, const Candidate& b) {
        return a.rank != b.rank ? better_score(a.rank, b.rank) : a.serial < b.serial;
    };

    auto result = initial_result(p);
    auto& [answer, best, layers, evaluated, kept] = result;
    auto stop = [&] { return options.stop(layers); };
    std::vector<Node> beam;
    beam.push_back({p.make_initial_state(), {}});
    if (auto score = p.final_score(beam.front().state); score && (!best || better_score(*score, *best))) {
        best = score;
        answer.clear();
    }

    const int width = options.width;
    while (width > 0 && !stop()) {
        std::vector<Candidate> top;
        for (const auto& parent : beam) {
            if (stop()) break;
            for (auto move : p.generate_moves(parent.state)) {
                if (stop()) break;
                auto child = parent.state;
                p.apply_move(child, move);
                ++evaluated;
                // 選抜から漏れても提出可能な手順は残す。保存後も候補に含める。
                if (auto score = p.final_score(child); score && (!best || better_score(*score, *best))) {
                    best = score;
                    answer = parent.path;
                    answer.push_back(move);
                }
                Candidate c{p.evaluate(child), evaluated, &parent, std::move(move), std::move(child)};
                // ヒープの先頭は残した中で最も弱い候補。
                if (int(top.size()) == width && !better(c, top.front())) continue;
                if constexpr (BeamKeys<P>::enabled) {
                    // 基本版は幅を超えて盤面を保持せず、上位候補内だけを調べる。
                    auto key = p.make_key(c.state);
                    auto old = std::find_if(top.begin(), top.end(), [&](const Candidate& other) {
                        return p.make_key(other.state) == key;
                    });
                    if (old != top.end()) {
                        if (better(c, *old)) {
                            *old = std::move(c);
                            std::make_heap(top.begin(), top.end(), better);
                        }
                        continue;
                    }
                }
                if (int(top.size()) == width) {
                    std::pop_heap(top.begin(), top.end(), better);
                    top.pop_back();
                }
                top.push_back(std::move(c));
                std::push_heap(top.begin(), top.end(), better);
            }
        }
        if (stop() || top.empty()) break;
        std::sort_heap(top.begin(), top.end(), better);
        std::vector<Node> next;
        next.reserve(top.size());
        for (auto& c : top) {
            if (stop()) break;
            next.push_back({std::move(c.state), c.parent->path});
            next.back().path.push_back(std::move(c.move));
        }
        if (next.size() != top.size()) break;  // 層の途中で止まったら前の層を使う
        kept += next.size();
        beam = std::move(next);
        ++layers;
    }
    if (!best) answer = std::move(beam.front().path);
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
              << " kept=" << result.kept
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
