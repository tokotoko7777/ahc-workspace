#include "library/masked-bfs-workspace.hpp"
#include <iostream>
#include <vector>

int main() {
  // 0 is the entrance, 3 is the destination. Open either corridor 1 or 2.
  const std::vector<std::vector<int>> g{{1, 2}, {0, 3}, {0, 3}, {1, 2}};
  MaskedBfsWorkspace left(4), right(4);
  left.run(g, 0, [](int v) { return v != 2; });
  right.flood(g, 0, [](int v) { return v != 1; });
  std::cout << left.distance(3) << ' ' << left.parent(3) << ' '
            << right.reachable(3) << '\n';  // 2 1 1
}
