// AHC_SOURCE: template/beam/simple.cpp
// Source: https://github.com/tokotoko7777/ahc-workspace/blob/docs/ahc-library-copy-parts/template/beam/simple.cpp
// 基本ビーム。全文を main.cpp に貼り、定数と Problem を変更する。
// 例: N (0..60) と N 組の x y。全点を一度ずつ訪れる順番 (0 始まり) を出力。
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <string>
#include <utility>
#include <vector>

constexpr int TIME_LIMIT_MS = 1800;  // 2 秒なら選抜・復元・出力の余裕を取る
constexpr int BEAM_WIDTH = 64;

struct Problem {
    using Score = long long;  // 最大化。距離最小化なら -距離で統一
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
    bool is_complete(const State& s) const { return int(s.path.size()) == n; }
    Score rank_score(const State& s) const { return s.score; }  // 途中の順位値
    Score final_score(const State& s) const { return s.score; }  // 完成時の本当の得点
    void print_answer(const State& s) const {
        for (int i = 0; i < n; ++i) std::cout << (i ? " " : "") << s.path[i];
        std::cout << '\n';
    }

    // 合法な子を順に渡す。重い列挙の途中でも時間切れなら false。
    bool generate_children(const State& s, auto visit, auto stop) const {
        for (int city = 0; city < n; ++city) {
            if (stop()) return false;
            if (std::find(s.path.begin(), s.path.end(), city) != s.path.end()) continue;
            State child = s;
            if (!s.path.empty()) child.score += edge(s.path.back(), city);
            child.path.push_back(city);
            visit(std::move(child));
        }
        return true;
    }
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
    using State = Problem::State;
    long long generated = 0, kept = 0;
    auto best = p.make_fallback();
    auto save = [&](const State& s) {
        if (p.final_score(s) > p.final_score(best)) best = s;
    };
    std::vector<State> beam{p.make_initial_state()};
    if (p.is_complete(beam.front())) {
        save(beam.front());
        beam.clear();
    }
    while (!beam.empty() && width > 0 && !stop()) {
        std::vector<State> next;
        auto visit = [&](State child) {
            ++generated;
            if (p.is_complete(child)) save(child);  // 幅で落とす前に完成解を比較
            else next.push_back(std::move(child));
        };
        for (const State& parent : beam) {
            if (!p.generate_children(parent, visit, stop)) break;
        }
        if (stop()) break;
        // 同点なら生成順を保つ。rank_score が重ければ子の生成時に保存する。
        std::stable_sort(next.begin(), next.end(), [&](const State& a, const State& b) {
            return p.rank_score(a) > p.rank_score(b);
        });
        if (int(next.size()) > width) next.resize(width);
        kept += next.size();
        beam = std::move(next);
        ++depth;
    }
    p.print_answer(best);
    std::cerr << "depth=" << depth << " generated=" << generated << " kept=" << kept
              << " best_score=" << p.final_score(best) << '\n';
}
