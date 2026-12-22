// AHC_SOURCE: examples/route/beam/simple.cpp
// Source: https://github.com/tokotoko7777/ahc-workspace/blob/docs/ahc-search-skeletons/examples/route/beam/simple.cpp
// 基本ビーム。経路の完成例。入力と出力は examples/route/README.md を参照。
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <optional>
#include <string>
#include <utility>
#include <vector>

constexpr int TIME_LIMIT_MS = 1800;  // 2 秒制の例。入出力・重い 1 手に余裕を取る
constexpr int BEAM_WIDTH = 64;  // 1 層に残す途中状態の上限

// ===== 問題部 =====
struct Problem {
    using Score = long long;  // 最大化。距離最小化なら -距離で統一
    using Rank = Score;
    struct State {
        std::vector<int> path;
        Score score = 0;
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
    State make_fallback() const {  // 途中で打ち切っても出力できる完成解
        State s;
        s.path.resize(n);
        std::iota(s.path.begin(), s.path.end(), 0);
        for (int i = 1; i < n; ++i) s.score += edge(i - 1, i);
        return s;
    }
    std::optional<Score> final_score(const State& s) const {
        if (int(s.path.size()) != n) return std::nullopt;
        return s.score;
    }
    Rank rank_score(const State& s) const { return s.score; }
    void print_answer(const State& s) const {
        for (int i = 0; i < n; ++i) std::cout << (i ? " " : "") << s.path[i];
        std::cout << '\n';
    }
    std::vector<State> generate_children(const State& s) const {
        std::vector<State> children;
        for (int city = 0; city < n; ++city) {
            if (std::find(s.path.begin(), s.path.end(), city) != s.path.end()) continue;
            State child = s;
            if (!s.path.empty()) child.score += edge(s.path.back(), city);
            child.path.push_back(city);
            children.push_back(std::move(child));
        }
        return children;
    }
};

// ===== 探索部（ここから下はそのまま） =====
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
    using State = Problem::State;
    auto best = p.make_fallback();
    auto best_score = p.final_score(best);
    if (!best_score) {
        std::cerr << "make_fallback() が未完成です\n";
        return 1;
    }
    std::vector<State> beam;
    auto save = [&](const State& s) {
        auto value = p.final_score(s);
        if (!value) return false;
        if (*value > *best_score) {
            best = s;
            best_score = value;
        }
        return true;
    };
    auto root = p.make_initial_state();
    if (!save(root)) beam.push_back(std::move(root));

    struct Candidate { Problem::Rank rank; long long serial; State state; };
    auto better = [](const Candidate& a, const Candidate& b) {
        return a.rank != b.rank ? a.rank > b.rank : a.serial < b.serial;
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
    p.print_answer(best);
    std::cerr << "depth=" << depth << " generated=" << generated << " kept=" << kept
              << " best_score=" << *best_score << '\n';
}
