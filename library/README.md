# main.cpp に貼る部品

**下のファイル名を開く → 右上の「Copy raw file」で全文をコピー → `main.cpp` の先頭に貼る。**
標準ヘッダと出典 URL を含め、使う部品ごとに 1 回だけ貼ります。手元のエディタなら全選択で OK です。
そのまま 1 ファイルで使えます。事前生成、Python、コミット指定は不要です。

| やりたいこと | 全文をコピーするファイル | 呼び出し例 |
|---|---|---|
| 道を消すと分断されるか調べる | [lowlink.hpp](lowlink.hpp) | `g.is_bridge(id)` / `g.is_articulation(v)` |
| 最寄りの拠点と距離をまとめて求める | [multi-source-bfs.hpp](multi-source-bfs.hpp) | `ahc::multi_source_bfs(adj, starts)` |
| 交換候補の異なる 2 点を一様に選ぶ | [distinct-pair.hpp](distinct-pair.hpp) | `ahc::distinct_pair(n, rng)` |
| 交換による得点差を近くの辺だけで求める | [edge-swap-delta.hpp](edge-swap-delta.hpp) | `g.delta(x, a, b, cost)` |

以下はそれぞれ対応するヘッダの下に貼って動く最小例です。自分の `main` があるときは中の呼び出しだけ使います。

## 道を消せるか調べる

[lowlink.hpp](lowlink.hpp) を貼ります。無向グラフの辺番号は入力順で 0 始まりです。

```cpp
#include <iostream>
int main() {
  ahc::Lowlink g(4, {{0, 1}, {1, 2}, {2, 0}, {2, 3}});
  std::cout << g.is_bridge(3) << ' ' << g.is_articulation(2) << ' '
            << g.components_after_removing(2) << '\n';  // 1 1 2
}
```

- **削除**　連結な通路網から 1 本だけ消すなら橋を、1 マスだけ塞ぐなら関節点を除外します。入口など必ず残す点は別に守ります。
- **移動**　迂回路を先に足し、その状態で Lowlink を作ってから元の道の削除を判定します。元は橋でも、追加後なら消せることがあります。
- 判定は同じグラフからの単独削除用です。変更を採用したら作り直します。複数の非関節点を同時に消せる保証はありません。
- `components()` は現在、`components_after_removing(v)` は頂点 v を除いた後のグラフ全体の連結成分数です。孤立点を消すと 1 減ります。非連結・平行辺・自己ループに対応し、再帰を使いません。前処理 O(V+E)、各判定 O(1)。

## 最寄りの拠点を選ぶ

[multi-source-bfs.hpp](multi-source-bfs.hpp) を貼ります。全始点から重みなしの辺をたどり、同距離なら始点リストで先の方を選びます。到達不能は両方 -1 です。

```cpp
#include <iostream>
int main() {
  std::vector<std::vector<int>> adj{{1}, {0, 2}, {1}, {}};
  auto r = ahc::multi_source_bfs(adj, {2, 0});
  std::cout << r.source[1] << ' ' << r.distance[1] << ' ' << r.distance[3] << '\n';  // 2 1 -1
}
```

## 交換する 2 点を選ぶ

[distinct-pair.hpp](distinct-pair.hpp) を貼ります。`[0,n)` の順序付きペアを等確率で選びます。候補が 2 点未満なら `std::nullopt` を返します。

```cpp
#include <iostream>
int main() {
  std::mt19937 rng(42);
  if (auto p = ahc::distinct_pair(10, rng)) {
    auto [i, j] = *p;
    std::cout << (i != j) << '\n';  // 1
  }
}
```

## 交換の得点差を調べる

[edge-swap-delta.hpp](edge-swap-delta.hpp) を貼ります。各辺のコストが両端の値と辺番号だけで決まる場合に使えます。
`delta` は配列を変更せず、新しい総和から古い総和を引きます。採用時だけ自分で交換します。

```cpp
#include <iostream>
int main() {
  ahc::EdgeSwapDelta g(3, {{0, 1}, {1, 2}});
  std::vector<int> x{0, 0, 1};
  auto cost = [](int /* 辺番号 */, int u, int v) { return u != v; };
  std::cout << g.delta(x, 1, 2, cost) << '\n';  // 1
}
```

前処理 O(V+E)、交換の評価は O(deg(a)+deg(b))。端点は入力順で、両方に接する辺は 1 回だけ数えます。コスト、差、途中の総和が `long long` に収まる整数を使います。

## よく使う既存部品

| 目的 | そのまま貼るファイル |
|---|---|
| 残り時間・乱数・最良解 | [timer.hpp](timer.hpp) / [random.hpp](random.hpp) / [best-keeper.hpp](best-keeper.hpp) |
| 反復ごとの初期化や候補集合を軽くする | [stamp-array.hpp](stamp-array.hpp) / [dense-int-set.hpp](dense-int-set.hpp) / [top-k.hpp](top-k.hpp) |
| 変更を試して戻す | [rollback-array.hpp](rollback-array.hpp) / [rollback-dsu.hpp](rollback-dsu.hpp) |
| 経路長と被覆の差分を計算する | [route-utils.hpp](route-utils.hpp) / [coverage-counter.hpp](coverage-counter.hpp) |

[全ヘッダの使い方](../docs/LIBRARY_REFERENCE.md) · [include と任意の一括展開](../USAGE.md) · [ライセンス](../LICENSE)
