// Private instrumentation for frozen public development cases; not submitted.
#include <cstdlib>
#include <fstream>
#include <string>
namespace masked_tape {
inline int slot = 0;
inline int written = 0;
inline std::ofstream& tape_file(const char* dest) {
  static std::ofstream out(dest);
  return out;
}
template<class Graph, class Allow>
void capture(char kind, int mode, const Graph& graph, int start, const Allow& allow) {
  static const char* dest = std::getenv("AHC_MASKED_BFS_TAPE");
  if (!dest || written >= 128) return;
  std::ofstream& tape=tape_file(dest);
  if (!tape) std::abort();
  ++written;
  tape << kind << ' ' << mode << ' ' << graph.size() << ' ' << start << ' ';
  for (int v = 0; v < static_cast<int>(graph.size()); ++v) tape << char('0' + bool(allow(v)));
  tape << '\n';
  for (const auto& row : graph) {
    tape << row.size();
    for (int v : row) tape << ' ' << v;
    tape << '\n';
  }
  tape.flush();
}
}
