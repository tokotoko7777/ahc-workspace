// Source: https://github.com/tokotoko7777/ahc-workspace/blob/main/library/shortest-superstring.hpp
// Copyright (c) 2026 tokotoko7777 and contributors (MIT)
#ifndef AHC_WORKSPACE_LIBRARY_SHORTEST_SUPERSTRING_HPP
#define AHC_WORKSPACE_LIBRARY_SHORTEST_SUPERSTRING_HPP

// 全入力を連続部分文字列として含む最短の文字列を探す。長さはバイト数。exact_limit は非負。
// auto r = ShortestSuperstring::solve({"abc", "bcd", "cd"});  // r.text は "abcd"
// n 個、総長 L、空文字・重複・包含を除いた後の個数 k。前処理と両端への貪欲は時間 O(n(L+1))、空間 O(n+L)。
// k <= min(exact_limit, 19) なら追加で時間 O(k² 2^k)、空間 O(k 2^k) の部分集合 DP。0 指定で DP を省く。
#include <algorithm>
#include <bit>
#include <cstddef>
#include <deque>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace ahc {
class ShortestSuperstring {
  struct Pattern {
    std::string_view word;
    std::vector<std::size_t> prefix;

    explicit Pattern(std::string_view s) : word(s), prefix(s.size()) {
      for (std::size_t i = 1; i < s.size(); ++i) {
        auto j = prefix[i - 1];
        while (j && s[i] != s[j]) j = prefix[j - 1];
        prefix[i] = j + (s[i] == s[j]);
      }
    }

    // KMP。完全一致がなければ、text の接尾辞と word の接頭辞が一致する最長の長さ。
    std::size_t match(std::string_view text) const {
      std::size_t j = 0;
      for (char c : text) {
        while (j && c != word[j]) j = prefix[j - 1];
        if (c == word[j] && ++j == word.size()) break;
      }
      return j;
    }

    // 包含を除去済みなので、直前の語の末尾だけを見ればよい。
    std::size_t overlap(const Pattern& prev) const {
      const auto len = std::min(prev.word.size(), word.size());
      return match(prev.word.substr(prev.word.size() - len));
    }
  };
  using Words = std::vector<Pattern>;

 public:
  struct Result {
    std::size_t value;
    std::string text;
    bool optimal;
  };

  static Result solve(const std::vector<std::string>& words, int exact_limit = 17) {
    if (exact_limit < 0) throw std::invalid_argument("ShortestSuperstring requires a nonnegative limit");
    Words kept;
    for (std::size_t i = 0; i < words.size(); ++i) {
      if (words[i].empty()) continue;
      Pattern p(words[i]);
      bool contained = false;
      for (std::size_t j = 0; j < words.size(); ++j) {
        if (words[j].size() < p.word.size()) continue;
        if (words[j].size() == p.word.size() && j >= i) continue;  // 同一語は最初の 1 個だけ残す
        if (p.match(words[j]) == p.word.size()) {
          contained = true;
          break;
        }
      }
      if (!contained) kept.push_back(std::move(p));
    }
    if (kept.empty()) return {0, {}, true};
    const int k = static_cast<int>(kept.size());
    const bool exact = k <= std::min(exact_limit, 19);
    auto order = exact ? optimal_order(kept) : greedy_order(kept);
    std::string text(kept[order.front()].word);
    for (int i = 1; i < k; ++i) {
      const auto& word = kept[order[i]];
      text += word.word.substr(word.overlap(kept[order[i - 1]]));
    }
    return {text.size(), std::move(text), exact || k == 1};
  }

 private:
  static std::deque<int> optimal_order(const Words& words) {
    const int k = static_cast<int>(words.size());
    std::vector<std::size_t> overlap(k * k);
    for (int i = 0; i < k; ++i)
      for (int j = 0; j < k; ++j)
        if (i != j) overlap[i * k + j] = words[j].overlap(words[i]);

    // 総長は固定なので、隣接する語の重なりの総和を最大化する。
    // dp[s,i] は i から始めて集合 s を並べたときの最大の重なり。
    const unsigned all = (1u << k) - 1;
    std::vector<std::size_t> dp((all + 1) * k);
    auto next = [&](int from, unsigned rest) {
      std::size_t best = 0;
      int id = -1;
      for (unsigned t = rest; t; t &= t - 1) {
        const int j = std::countr_zero(t);
        const auto score = dp[rest * k + j] + (from < 0 ? 0 : overlap[from * k + j]);
        if (id < 0 || score > best) best = score, id = j;
      }
      return std::pair{best, id};
    };
    for (unsigned s = 1; s <= all; ++s) {
      for (unsigned t = s; t; t &= t - 1) {
        const int i = std::countr_zero(t);
        dp[s * k + i] = next(i, s ^ (1u << i)).first;
      }
    }
    std::deque<int> order;
    for (unsigned s = all; s;) {
      const int i = next(order.empty() ? -1 : order.back(), s).second;
      order.push_back(i);
      s ^= 1u << i;
    }
    return order;
  }

  static std::deque<int> greedy_order(const Words& words) {
    // 最長の語から始め、左右のどちらかと最も長く重なる語をつなぐ。
    const int k = static_cast<int>(words.size());
    int start = 0;
    for (int i = 1; i < k; ++i)
      if (words[i].word.size() > words[start].word.size()) start = i;
    std::deque<int> order{start};
    std::vector<bool> used(k);
    used[start] = true;
    for (int step = 1; step < k; ++step) {
      std::size_t best = 0;
      int id = -1;
      bool prepend = false;
      for (int i = 0; i < k; ++i) {
        if (used[i]) continue;
        const auto left = words[order.front()].overlap(words[i]);
        const auto right = words[i].overlap(words[order.back()]);
        if (id < 0 || std::max(left, right) > best) {
          best = std::max(left, right);
          id = i;
          prepend = left > right;
        }
      }
      if (prepend) order.push_front(id);
      else order.push_back(id);
      used[id] = true;
    }
    return order;
  }
};
}  // namespace ahc

#ifndef AHC_NO_SHORT_NAMES
using ahc::ShortestSuperstring;
#endif

#endif  // AHC_WORKSPACE_LIBRARY_SHORTEST_SUPERSTRING_HPP
