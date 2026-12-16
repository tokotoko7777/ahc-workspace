# ActiveStripIndex: 確定マスが増える盤面の壁付き可動区間
固定壁と、増えるだけの使用禁止セルを持つ格子向け。禁じたセルを再度使えるようにする用途には使わない。追加すると変わるのはそのセルを通る二本の区間だけ。行/列の未訪問ビット集合はコピーなので、同じ盤面から複数回BFSしても永続状態を汚さない。

```cpp
#include "active_strip_index.hpp"
ahc::ActiveStripIndex<20,20>::WallRows east{};
ahc::ActiveStripIndex<20,20>::WallCols south{};
// east[r]のbit cは(r,c)-(r,c+1)、south[c]のbit rは(r,c)-(r+1,c)。
ahc::ActiveStripIndex<20,20> live(east,south);
live.erase(21);                    // (1,1)を確定して以降は使わない
auto horizontal = live.bounds(22,0); // [lo,hi) の列範囲
auto pending = live.unvisited();
pending.mark(22);
auto bits = pending.in_lane(0,1,horizontal.lo,horizontal.hi);
decltype(pending)::ascending(bits,[](int c){ /* 列cを元と同じ昇順で訪問 */ });
```

実問題側は [次の短手層に入れるカード位置の列挙](../fast-frontier.cpp) と [同乗を再評価する版](../broad-frontier.cpp)。提出の独立1ファイルには処理を直接展開した。テストは4サイズ、固定壁・ランダム削除の後に愚直な壁までの走査へ照合する。`g++ -std=gnu++23 test_active_strip.cpp && ./a.out`。
