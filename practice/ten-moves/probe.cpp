// 各問題の score() で一手ずつ全再計算する。探索の差分計算や sweep()
// は呼ばない。 ビルドと入出力の例は audit.py を参照。
#define main solution_main
#include TASK_FILE
#undef main
using Patch = vector<pair<int, int>>;
vector<pair<ll, Patch>> edits;
V base;
ll origin;
void offer(Patch p) {
  for (auto [i, b] : p) x[i] = b;
  ll d = score() - origin;
  assert(d <= 0);
  edits.emplace_back(d, p);
  for (auto [i, b] : p) x[i] = base[i];
}
int main() {
  read_problem();
  int a;
  while (cin >> a) x.push_back(a);
  base = x;
  origin = score();
  int len = x.size();
  for (int i = 0; i < len; i++) {
#if defined(CASE_A) || defined(CASE_F)
    for (int j = 0; j < i; j++) offer({{i, x[j]}, {j, x[i]}});
#ifdef CASE_A
    for (int r = 0; r < 4; r++)
      if (x[i] % 4 != r) offer({{i, 4 * (x[i] / 4) + r}});
#endif
#elif defined(CASE_B) || defined(CASE_I)
    for (int j = 0; j < n; j++)
      if (find(x.begin(), x.end(), j) == x.end()) offer({{i, j}});
#elif defined(CASE_C)
    int row = level[i + 1];
    for (int j = left_end[row - 1]; j < left_end[row]; j++)
      if (j != x[i]) offer({{i, j}});
#elif defined(CASE_D) || defined(CASE_G)
    for (int j = 0; j < k; j++)
      if (j != x[i]) offer({{i, j}});
#elif defined(CASE_E)
    for (int j = 0; j < 2 * (w - rock[i].k + 1); j++)
      if (j != x[i]) offer({{i, j}});
#elif defined(CASE_H)
    if (i % 2 == 0)
      for (int j = 0; j < i; j += 2) {
        offer({{i, x[j]}, {j, x[i]}});
        offer({{i + 1, x[j]}, {j, x[i + 1]}});
      }
#elif defined(CASE_J)
    offer({{i, 1 - x[i]}});
#endif
  }
  int tied = 0;
  for (auto& e : edits) tied += e.first == 0;
  cout << origin << " " << edits.size() << " " << tied << endl;
  if (getenv("ONLY_ONE")) return 0;
  stable_sort(edits.begin(), edits.end(),
              [](const auto& a, const auto& b) { return a.first > b.first; });
  // 探すのは具体例1件。二手近傍を網羅したという意味ではない。
  int first = tied, count = edits.size() - first;
  mt19937 pick(791);
  for (int trial = 0; trial < 75000 && count >= 2; trial++) {
    int pool = min(count, 64 + trial / 8);
    auto& u = edits[first + pick() % pool];
    auto& v = edits[first + pick() % pool];
    bool ok = true;
    for (auto [a, b] : u.second)
      for (auto [c, d] : v.second) {
        if (a == c) ok = false;
#if defined(CASE_B) || defined(CASE_I)
        if (b == d) ok = false;
#elif defined(CASE_H)
        if (a / 2 == c / 2) ok = false;
#endif
      }
    if (!ok) continue;
    x = base;
    for (auto [i, j] : u.second) x[i] = j;
    for (auto [i, j] : v.second) x[i] = j;
    ll gain = score() - origin;
    if (gain <= 0) continue;
    for (auto* e : {&u, &v}) {
      cout << e->first;
      for (auto [i, j] : e->second) cout << " " << i << " " << j;
      cout << "\n";
    }
    cout << gain << "\n";
    break;
  }
}
