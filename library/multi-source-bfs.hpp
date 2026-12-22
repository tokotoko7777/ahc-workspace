// Source: https://github.com/tokotoko7777/ahc-workspace/blob/main/library/multi-source-bfs.hpp
// Source: https://github.com/tokotoko7777/ahc-workspace/blob/docs/ahc-library-copy-parts/library/multi-source-bfs.hpp
// Copyright (c) 2026 tokotoko7777 and contributors (MIT)
#ifndef AHC_WORKSPACE_LIBRARY_MULTI_SOURCE_BFS_HPP
#define AHC_WORKSPACE_LIBRARY_MULTI_SOURCE_BFS_HPP

// 全ての始点から同時に BFS。距離と最寄りの始点番号を返す。同距離は始点リストの先頭優先。
// auto r = multi_source_bfs({{1}, {0, 2}, {1}}, {2, 0});
// r.distance[1] == 1、r.source[1] == 2。到達不能なら両方 -1。
#include <cassert>
#include <queue>
#include <vector>

namespace ahc {
struct MultiSourceBfsResult {
  std::vector<int> distance, source;
};

// adj[v] は v から進める頂点。逆向きに知りたい場合は辺を反転して渡す。
inline MultiSourceBfsResult multi_source_bfs(
    const std::vector<std::vector<int>>& adj, const std::vector<int>& starts) {
  MultiSourceBfsResult r{std::vector<int>(adj.size(), -1), std::vector<int>(adj.size(), -1)};
  std::queue<int> q;
  for (int s : starts) {
    assert(0 <= s && s < static_cast<int>(adj.size()));
    if (r.distance[s] != -1) continue;
    r.distance[s] = 0;
    r.source[s] = s;
    q.push(s);
  }
  while (!q.empty()) {
    const int v = q.front();
    q.pop();
    for (int u : adj[v]) {
      assert(0 <= u && u < static_cast<int>(adj.size()));
      if (r.distance[u] != -1) continue;
      r.distance[u] = r.distance[v] + 1;
      r.source[u] = r.source[v];
      q.push(u);
    }
  }
  return r;
}
}  // namespace ahc

#ifndef AHC_NO_SHORT_NAMES
using ahc::MultiSourceBfsResult;
using ahc::multi_source_bfs;
#endif

#endif  // AHC_WORKSPACE_LIBRARY_MULTI_SOURCE_BFS_HPP
