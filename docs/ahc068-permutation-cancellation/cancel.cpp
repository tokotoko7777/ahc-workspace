#pragma GCC optimize("O3")
#include <algorithm>
#include <charconv>
#include <iostream>
#include <numeric>
#include <string_view>
#include <utility>
#include <vector>

// Standalone research pass: stdin is an official output, not a puzzle input.
struct Op {
    char d;
    int r, c, h, w;
    bool operator==(const Op&) const = default;
};

std::vector<std::pair<int, int>> pairs(Op s, int n) {
    std::vector<std::pair<int, int>> v;
    int h = s.d == 'V' ? s.h / 2 : s.h, w = s.d == 'H' ? s.w / 2 : s.w;
    int delta = s.d == 'V' ? h * n : w;
    for (int y = s.r; y < s.r + h; ++y)
        for (int x = s.c; x < s.c + w; ++x)
            v.emplace_back(y * n + x, y * n + x + delta);
    return v;
}

int partner(Op s, int p, int n) {
    int y = p / n - s.r, x = p % n - s.c;
    if (y < 0 || x < 0 || y >= s.h || x >= s.w) return p;
    int offset = s.d == 'V' ? y : x;
    int half = (s.d == 'V' ? s.h : s.w) / 2;
    int delta = s.d == 'V' ? half * n : half;
    return p + (offset < half ? delta : -delta);
}

std::vector<Op> reduce(std::vector<Op> v, int n, bool equal_only) {
    constexpr int radius = 8;
    std::vector<int> f(n*n), inv(n*n);
    int i = 0;
    while (i + 1 < int(v.size())) {
        const auto first = pairs(v[i], n);
        std::iota(f.begin(), f.end(), 0);
        std::iota(inv.begin(), inv.end(), 0);
        bool deleted = false;
        for (int j = i + 1; j < int(v.size()) && j <= i + radius; ++j) {
            const Op b = v[j];
            if ((!equal_only || v[i] == b) && b.h*b.w == 2*int(first.size()) &&
                std::all_of(first.begin(), first.end(), [&](auto uv) {
                    return partner(b, f[uv.first], n) == f[uv.second];
                })) {
                v.erase(v.begin()+j);
                v.erase(v.begin()+i);
                i = std::max(0, i-radius);
                deleted = true;
                break;
            }
            for (auto [u,w] : pairs(b, n)) {
                std::swap(f[inv[u]], f[inv[w]]);
                std::swap(inv[u], inv[w]);
            }
        }
        if (!deleted) ++i;
    }
    return v;
}

int main(int argc, char** argv) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    if (argc != 3) return 2;
    int n = 0;
    std::string_view s = argv[1], mode = argv[2];
    auto [p, e] = std::from_chars(s.data(), s.data()+s.size(), n);
    if (p != s.data()+s.size() || e != std::errc{} || n < 2 || n > 100 ||
        (mode != "equal" && mode != "full")) return 2;
    std::vector<Op> v;
    for (Op a; std::cin >> a.d >> a.r >> a.c >> a.h >> a.w;) {
        if ((a.d != 'V' && a.d != 'H') || a.r < 0 || a.c < 0 || a.h <= 0 || a.w <= 0 ||
            a.r >= n || a.c >= n || a.h > n-a.r || a.w > n-a.c ||
            (a.d == 'V' ? a.h : a.w) % 2) return 2;
        v.push_back(a);
    }
    if (!std::cin.eof()) return 2;
    auto out = reduce(v, n, mode == "equal");
    for (auto [d,r,c,h,w] : out) std::cout << d << ' ' << r << ' ' << c << ' ' << h << ' ' << w << '\n';
}
