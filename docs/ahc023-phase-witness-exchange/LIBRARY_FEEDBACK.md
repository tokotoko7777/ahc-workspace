
# ライブラリ改善提案: 1頂点を除いたときの到達ID
[single_blocker_index.hpp](single_blocker_index.hpp) は、既存の連結成分に「塞いでいる一つを開けることで入口とつながる」という差分を付ける小さな部品。各局面で非負のIDが塞ぐ頂点は高々1点。複数頂点を一つの操作で同時に開ける場合や2個を一緒に外す場合は、この索引だけで判定できない。

```cpp
one_gate::Atlas first(graph, start, closed_owner_before);
one_gate::Atlas second(graph, start, closed_owner_after);
std::vector<int> removable;
first.common(target, second, [&](int id){ removable.push_back(id); });
// 両側とも最初から到達可能なら、除くべきIDを列挙しない。
// 特定のIDで両端に着けるかを聞く場合は supports() をそれぞれ呼ぶ。
```

用途は既存BFSを作物IDの数だけ掛ける代わりに、空き成分と境界を1回構成して、確実性の高い候補を得ること。区間占有や後続仕事の合法性はアプリ層で別途検査する。実問題の利用箇所は候補生成 rankDoor、および [独立全削除テスト](test_gate_atlas.cpp)。現在リポジトリに同様の共用APIが見当たらず、その場で成分→IDの索引を実装したもの。一般部品として追加するなら、IDが単一頂点という前提と ANY / NONE / 明示集合の区別を仕様にする。

別の不便は日内の2局面を同じ占有配列として扱いにくいこと。共有グラフのキー q と、それぞれの仕事集合（収穫q・植付q+1）を別に保持すると、低リンクと到達を一つにできる。今回は問題固有の栽培ルールを含むため、研究ソースに残し、汎用側には公開しない。
