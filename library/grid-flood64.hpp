// Source: https://github.com/tokotoko7777/ahc-workspace/blob/fbfbe26165951da3b97c5783e8561213305c8fbe/library/grid-flood64.hpp
// Copyright (c) 2026 tokotoko7777 and contributors (MIT)
#ifndef AHC_WORKSPACE_GRID_FLOOD64_HPP
#define AHC_WORKSPACE_GRID_FLOOD64_HPP

#include <cassert>
#include <cstdint>
#include <limits>
#include <vector>

namespace ahc {
// 幅 1..64 の 4 近傍。1 行を 1 語で表し、列 c はビット c（最下位が 0）。
// GridFlood64 f(h, w);
// f.block_right(r, c);  // (r,c) と (r,c+1) の間を両方向とも閉じる（任意）
// const auto& area = f.run(open, seeds, k);  // 開いた始点から k 歩以内。k 省略で全域
// open, seeds は高さ分の vector<uint64_t>。結果は次の run まで有効。
class GridFlood64 {
  using Row = std::uint64_t;
  int h_, w_;
  Row mask_;
  std::vector<Row> right_, down_, front_, next_, reached_;

 public:
  GridFlood64(int h, int w) : h_(h), w_(w) {
    assert(h > 0 && 1 <= w && w <= 64);
    mask_ = ~Row{0} >> (64 - w);
    right_.assign(h, mask_ >> 1);
    down_.assign(h + 1, mask_);
    front_.assign(h + 2, 0);
    next_ = front_;
    reached_.resize(h);
  }

  void block_right(int r, int c) {
    assert(0 <= r && r < h_ && 0 <= c && c < w_ - 1);
    right_[r] &= ~(Row{1} << c);
  }
  void block_down(int r, int c) {
    assert(0 <= r && r < h_ - 1 && 0 <= c && c < w_);
    down_[r + 1] &= ~(Row{1} << c);
  }

  // 距離 D まで O(h(D+1))、メモリ O(h)。各呼び出しで通行マスクを変えられる。
  const std::vector<Row>& run(const std::vector<Row>& open, const std::vector<Row>& seeds,
                              int steps = std::numeric_limits<int>::max()) {
    assert(static_cast<int>(open.size()) == h_ && static_cast<int>(seeds.size()) == h_);
    assert(steps >= 0);
    for (int r = 0; r < h_; ++r)
      front_[r + 1] = reached_[r] = seeds[r] & open[r] & mask_;
    for (int d = 0; d < steps; ++d) {
      Row any = 0;
      for (int r = 0; r < h_; ++r) {
        const Row x = front_[r + 1];
        const Row adj = ((x & right_[r]) << 1) | ((x >> 1) & right_[r]) |
                        (front_[r] & down_[r]) | (front_[r + 2] & down_[r + 1]);
        const Row added = adj & open[r] & ~reached_[r];
        reached_[r] |= added;
        next_[r + 1] = added;
        any |= added;
      }
      if (!any) break;
      front_.swap(next_);
    }
    return reached_;
  }
};
}  // namespace ahc

#ifndef AHC_NO_SHORT_NAMES
using ahc::GridFlood64;
#endif

#endif  // AHC_WORKSPACE_GRID_FLOOD64_HPP
