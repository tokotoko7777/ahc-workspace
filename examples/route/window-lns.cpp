#include "library/route-window-dp.hpp"
#include "library/large-neighborhood-search.hpp"
// ↑ この 2 行を各ヘッダの全文で置き換えれば、次の行から末尾までを直貼りできる。
// Source: https://github.com/tokotoko7777/ahc-workspace/blob/main/examples/route/window-lns.cpp
// 0 から n-1 へ全点を 1 回ずつ通る。入力は n (2 以上) と n×n の有向費用行列。
#include <algorithm>
#include <cassert>
#include <iostream>
#include <numeric>
#include <optional>
#include <random>
#include <vector>

struct Problem {
    using Score = long long;
    struct State {
        std::vector<int> route;
        Score total;
    };
    std::vector<std::vector<int>> w;
    RouteWindowDP dp;
    int l, r;

    Score cost(int u, int v) const { return w[u][v]; }  // TODO 1 有向辺の費用
    Score sum(const State& s, int a, int b) const {
        Score z = 0;
        for (int i = a; i < b; ++i) z += cost(s.route[i], s.route[i+1]);
        return z;
    }

    void destroy(const State& cur, State& next, std::mt19937_64& rng, double) {
        // TODO 2 内側の順番だけを自由にする。両端の位置と区間外は固定。
        next = cur;
        int n = static_cast<int>(cur.route.size());
        int k = std::min(8, n - 2);
        l = std::uniform_int_distribution<int>(0, n - k - 2)(rng);
        r = l + k + 1;
    }

    std::optional<Score> repair(State& next, std::mt19937_64&, double, long double) {
        // TODO 3 区間の費用を差し替え、LNS へは完成解の総費用を返す。
        auto ans = dp.solve(next.route, l, r, [&](int u, int v) { return cost(u,v); });
        if (!ans) return std::nullopt;
        next.total += ans->cost - sum(next, l, r);
        ans->apply(next.route);
#ifdef AHC_VERIFY
        assert(next.total == sum(next, 0, static_cast<int>(next.route.size()) - 1));
#endif
        return next.total;
    }
};

int main() {
    // TODO 4 入力、合法な初期解、探索予算と出力を問題に合わせる。
    Problem p;
    int n;
    if (!(std::cin >> n) || n < 2) return 1;
    p.w.assign(n, std::vector<int>(n));
    for (auto& row : p.w) for (int& v : row) if (!(std::cin >> v)) return 1;
    Problem::State initial{std::vector<int>(n), 0};
    std::iota(initial.route.begin(), initial.route.end(), 0);
    initial.total = p.sum(initial, 0, n - 1);
    LnsOptions opt;
    opt.maximize = false;
    opt.iteration_limit = n <= 2 ? 0 : 200;
    opt.time_limit_ms = 1500;
    LargeNeighborhoodSearch<Problem> search(p, initial, initial.total, opt);
    search.run();
    const auto& route = search.best_state().route;
    for (int i = 0; i < n; ++i) std::cout << route[i] << (i+1 == n ? '\n' : ' ');
    std::cerr << "cost=" << search.best_score() << " steps=" << search.iterations() << '\n';
}
