# 時刻・通路・木上ビームの使い分け

[全ヘッダ](../library/README.md) · [探索の選び方](../SEARCH_GUIDE.md) · [貼る場所と提出](../USAGE.md)

| この条件なら | 丸ごと貼るもの | 自分で決めること |
|---|---|---|
| 同じマスでも時刻によって通れない | [space-time-bfs.hpp](../library/space-time-bfs.hpp) | 何時にどこを通れるか、待てるか、到着後も残るか |
| 幅 64 以下の盤面で到達範囲を何度も調べる | [grid-flood64.hpp](../library/grid-flood64.hpp) | 行ごとの空きマス、始点、辺の壁 |
| 1 本外して 1 本足す操作を何通りも試す | [lowlink.hpp](../library/lowlink.hpp) | 辺 ID と新しい両端点、採用後の再構築 |
| 盤面が大きく、1 手を正確に戻せる | [定手数](#木上ビーム) または [可変手数](#木上ビーム) | 順位、完成得点、更新と巻き戻し |

最初の 3 例は、表の各ヘッダの全文と対応するコード欄を順に直下の `main.cpp` へ貼れば動きます。

## 時空間 BFS

一本道 `0—1—2` で、時刻 5 に 0 から出発します。別の人が時刻 6 だけ 1 を使うので、1 手待って時刻 8 に着きます。

```cpp
#include <iostream>
int main() {
    std::vector<std::vector<int>> adj{{1}, {0,2}, {1}};
    PathReservations r(3, 10);      // 頂点数、最終時刻
    if (!r.reserve(6, {1}, false)) return 1;  // この人は 6 の後に消える
    SpaceTimeBfs bfs;
    auto path = bfs.find(adj, 0, 2, 5, 10,
        [&](int v, int t) { return r.free(v, t); },        // 到着時に空いている
        [&](int u, int v, int t) { return r.no_swap(u,v,t); }, // 逆走する相手なし
        true, r.goal_from(2));     // 待機可。2 に最後まで居残れる時刻以降
    if (path.empty() || !r.reserve(5, path)) return 1;
    for (int v : path) std::cout << v << ' ';  // 0 0 1 2
}
```

- 有向辺 1 本で 1 時刻。頂点も時刻も 0 始まり。`path[i]` は時刻 `t0+i` の位置です。始点と終点を含み、締切ちょうどまで許します。始点が塞がる、時間範囲が空、到達不能なら空列です。開始時にゴール条件を満たせば 1 要素です。
- 第 6 引数で頂点と到着時刻を、第 7 引数で移動元・移動先と**出発時刻**を検査します。例えば `r.free(v,t) && open[t][v]` で時刻ごとの閉鎖を追加。始点も検査し、待機には `step(u,u,t)` も必要です。第 8 引数を `false` にすると自己ループも禁止します。
- 1 人だけなら予約表は不要です。第 6 引数を自分の通行条件、第 7 引数を `[](int,int,int){ return true; }` にできます。履歴で燃料や鍵の有無が変わる場合はそれも頂点に含めます。
- 予約表は頂点の同時使用と逆向きの同時移動を拒否。立ち去る人の直後に入ることや、3 人以上の環状移動は許します。登録失敗時には何も変更しません。辺の有無や壁は探索側で検査します。開始前の位置は予約されません。
- 到着後も残るなら表の最終時刻まで待機可能な問題で `goal_from(goal)` を使います。これは最終予約時刻の翌時刻で、早い時刻のゴール通過は許します。別の動的な閉鎖や待機制限もある場合はその制限の最後の時刻も考慮します。到着直後に消えるなら下限を省き、登録も `reserve(t0, path, false)` とします。
- 表の時間範囲は `0..T`（`T < INT_MAX`、探索範囲もこの中）。初期化・メモリは O((T+1)V)、照会は O(1)、登録は居残りを含む長さに比例。先に入れた人を固定するので、行き詰まったら順序を変えて表を作り直します。全員の解が存在しないとは言えません。
- 到着まで D 手、到達不能なら調べた層までとして、探索は最悪 O((D+1)(V+E))、記憶は O((D+1)V)。親は経過時間の平坦配列、訪問印は 1 層分。同じ `bfs` を使えば最大使用量まで確保した領域を再利用できます。

## 64 列までの到達範囲

左上から 1 歩以内。上段の右隣との間には壁があります。

```cpp
#include <iostream>
int main() {
    GridFlood64 f(2, 3);
    f.block_right(0, 0);
    const auto& a = f.run({0b111, 0b111}, {1, 0}, 1);
    std::cout << a[0] << ' ' << a[1];  // 1 1
}
```

各行を `std::uint64_t` で表し、列 c は `1ULL << c`。`run(通行可能, 始点集合, 歩数)` は通行可能な始点から指定歩数以内の集合を返します。歩数省略で全域。結果の参照は次の `run` までです。
`block_right(r,c)` と `block_down(r,c)` は右・下の隣との間に固定の双方向の壁を置きます。障害物のあるマスは呼び出しごとに通行可能マスクで指定できます。
高さ H、探索距離 D で時間 O(H(D+1))、補助領域 O(H)。細長い迷路や少数のマスだけ調べる場合、経路復元には [通常の BFS](../library/grid-bfs.hpp) も候補です。

## 道を交換する

```cpp
#include <iostream>
int main() {
    Lowlink g(4, {{0,1}, {1,2}, {2,3}});
    std::cout << g.connected_after_exchange(1, 0, 3) << ' '   // 1
              << g.connected_after_exchange(1, 0, 1);        // 0
}
```

`connected_after_exchange(id,a,b)` は無向辺 id を消し、a–b を足した後に全体が連結かを返します。辺 ID は入力順。自己ループや平行辺を許します。
連結グラフの橋を抜くと、DFS の子の部分木と外側に分かれます。新しい両端がその境界をまたげば成功。非橋なら必ず成功です。
元が 2 成分なら非橋を外して成分間をつなぐ場合だけ成功し、3 成分以上なら失敗します。
前処理 O(V+E)、1 組 O(1)。照会はグラフを変更しません。**採用したら辺リストを更新して再構築**します。頂点の移動や複数辺の同時変更にはそのまま使えません。

## 木上ビーム

[4 種共通の書き換え手順](../template/beam/README.md) に、最短到達・T ターン以内・ちょうど T ターンの書き分けがあります。ここでは 1 行動に掛かる手数を変えて、層の違いを試します。

1. 1 手ずつなら [tree.cpp](../template/beam/tree.cpp)、1 行動で複数手進むなら [variable-cost-tree.cpp](../template/beam/variable-cost-tree.cpp) を直下の空の `main.cpp` に貼ります。
2. `#include "library/…hpp"` の **1 行**をそれぞれ [tree-beam-search.hpp](../library/tree-beam-search.hpp) または [cost-tree-beam-search.hpp](../library/cost-tree-beam-search.hpp) の全文で置き換えます。
3. `#error` から `struct Problem` の末尾までを実装します。動かしてみるなら下の例でその範囲を置き換えます。探索部は共通です。

### 1 歩か 2 歩進み、踏んだ点を集める

入力は N と 1〜N の各着地点の得点。0 から N ちょうどまで進みます。定手数版はジャンプ回数、可変手数版は進んだ距離で層を分けます。

```cpp
struct Problem {
    using Score = long long;
    struct State { int pos = 0; Score sum = 0; };
    struct Move { int jump; };
    int n;
    std::vector<Score> value;
    bool read_input() {
        if (!(std::cin >> n)) return false;
        value.resize(n+1);
        for (int i=1; i<=n; ++i) std::cin >> value[i];
        return true;
    }
    State make_initial_state() const { return {}; }
    std::pair<Score, std::vector<Move>> make_fallback() const {
        Score total = 0;
        for (auto v : value) total += v;
        return {total, std::vector<Move>(n, Move{1})};
    }
    void print_answer(const std::vector<Move>& moves) const {
        for (auto m : moves) std::cout << m.jump << ' ';
    }
    std::vector<Move> generate_moves(const State& s) const {
        std::vector<Move> out;
        for (int d : {1,2}) if (s.pos + d <= n) out.push_back({d});
        return out;
    }
    void apply_move(State& s, Move& m) const {
        s.pos += m.jump;
        s.sum += value[s.pos];
    }
    void revert_move(State& s, const Move& m) const {
        s.sum -= value[s.pos];
        s.pos -= m.jump;
    }
    Score evaluate(const State& s) const { return s.sum + s.pos; }
    std::optional<Score> final_score(const State& s) const {
        if (s.pos == n) return s.sum;
        return std::nullopt;
    }
    static constexpr bool DEDUP = true;
    using Key = int;
    Key make_key(const State& s) const { return s.pos; }
    int get_advance(const Move& m) const { return m.jump; } // 可変手数版だけで使う
    int max_generation() const { return n; }
};
```

入力 `4 5 -100 6 3` なら、既定の最大化では `1 2 1` と進んで 14 点です。冒頭の `MAXIMIZE` だけを `false` にすると、同じ入力で `2 2` と進んで −97 点です。順位値、同じ鍵の比較、最良の完成得点が一緒に最小化に切り替わります。

引数なしで時間制、`./solver 20 64` で最大 20 回の層の展開と幅 64、`./solver 0` で初期解を確認できます。標準エラーに進めた層数・評価件数・最良の完成得点が出ます。

**予備解を省く場合**　どちらの木上版でも、上の例から `make_fallback` 関数を丸ごと削除できます。既定の最大化で入力が `4 5 -100 6 3` の場合、同じ層数でも次の違いがあります。

| 実行例 | 定手数版 | 可変手数版 |
|---|---|---|
| `./solver 2 1` | 途中手順 `1 2` | 途中手順 `1 1` |
| `./solver 2 2` | 完成手順 `2 2`（−97 点） | 途中手順 `1 1` |
| `./solver 3 2` | 完成手順 `1 2 1`（14 点） | 完成手順 `1 1 2`（−92 点） |

可変手数版は、2 層目で位置 2 に着く `2` と `1 1` を同じ鍵で比較します。3 層目では位置 3 の候補を選抜しつつ、位置 4 に着く完成手順も保存します。途中手順を出力したときは標準エラーに `best=partial` と記録します。途中手順を認めない問題では [出力設定](../template/README.md#予備解を省略する) を確認してください。

- 候補ごとに盤面をコピーせず、1 個を更新・巻き戻しします。`Move` の行動部分は再実行可能にし、退避値は毎回書き直します。子の評価には累積点を含む**順位値そのもの**を返します。最良解は選抜前に `final_score` で比較し、改善したときだけ操作列を復元します。
- 同じ層の同じ位置なら、この例では残りの合法手と追加点が同じで、順位値の順も累積点と一致します。異なる資源や履歴が残るならそれも鍵に含め、証明できない間は `DEDUP = false`。ハッシュが衝突しても `==` で区別できる完全な鍵を使います。
- `step_and_observe(observer, stop)` と `step_with_key_and_observe(observer, stop)` は、途中で `stop()` が真になるとその層を破棄し、根まで巻き戻して `false` を返します。既に見つけた完成解は残ります。再開時には同じ候補を再び観測し得ます。可変手数版の確定済みの未来層も残ります。
- 1 回の列挙・評価・選抜や巻き戻しの途中には割り込みません。重い処理には内部でも時計確認を入れ、`TIME_LIMIT_MS` に出力までの余裕を持たせます。`BEAM_WIDTH` は状態と時間に合わせます。
- 1 回の展開でたどる木の辺数を L、新しい候補数を C、幅を B とすると、定手数版で更新・採点が定数なら平均 O(L+C+B log B)。履歴は深さ D まで O(DB)、候補は O(C)。可変手数版は到着層ごとに予約済みの候補を合流して選抜し、最大世代に比例した層の配列も持ちます。改善時の操作列復元は手順長に比例します。

## 過去問から拾える用途

- [AHC023 の検証記録](../problems/ahc023/README.md) では時期ごとに通路の連結を保ちます。固定時点の多くのマスを調べるなら行マスク、移動自体に時間がかかる設定なら時空間 BFS が候補です。毎月の植え付け順や収穫順の合法性には別の検査が要ります。
- [AHC007 の記録](../problems/ahc007/README.md) のように代替辺を考えるとき、固定した木の 1 辺交換なら Lowlink を使えます。実際のオンライン採否には未来の費用の見積もりも必要です。
- [AHC011](../examples/search/ahc011_tree_beam.cpp) のスライド操作と [AHC038](../examples/search/ahc038_variable_cost_beam.cpp) の腕の操作を読むと、1 手の単位の決め方を比べられます。これら既存例の鍵は 64 ビットのハッシュ単独で衝突の可能性があります。完全な鍵での照合は上のジャンプの例を参照してください。

これらは使いどころの説明です。保存済みの過去問の解法や点数は更新していません。

## 同じ仕事量での比較

[測定コード](../tests/bench_path_search.cpp) の合成入力で、各方式の仕事量と結果のチェックサムが一致することを確認しました。
表は AMD EPYC 9V74 の 1 コア、GCC 14.2、`-O2 -DNDEBUG` で各 1 回の予熱後に順序を交互にして 8 回ずつ測った中央値です。単位はバッチ全体の ms、倍率は比較元の時間を右の時間で割った値です。

| 比較元 → 試した方法 | 同じ入力・探索量 | 比較元 ms | 右の方法 ms | 倍率 |
|---|---|---:|---:|---:|
| 毎回構築 → 同じ時空間 BFS を再利用 | 32×32、800 経路、通行判定 761,298 回 | 6.673 | 4.377 | 1.52 倍 |
| 既存の経路を走査 → 予約表を構築して照会 | 32 人、300,000 移動の衝突判定 | 9.612 | 0.738 | 13.03 倍 |
| キュー → 行マスク | 32×32、1,200 盤、20 歩以内 | 7.200 | 1.071 | 6.72 倍 |
| キュー → 行マスク | 同じ盤で 1 歩以内 | 0.149 | 0.163 | 0.91 倍 |
| 毎回 DSU → Lowlink を先に構築 | 200 頂点、各 200 案を 100 組 | 14.389 | 1.355 | 10.62 倍 |
| 毎回 DSU → Lowlink を先に構築 | 同じグラフで各 1 案を 800 組 | 0.594 | 11.275 | 0.05 倍 |
| 基本ビーム → 木上ビーム | 4,096 バイトの配列、136,728 候補 | 20.804 | 3.926 | 5.30 倍 |
| 基本ビーム → 木上ビーム | 32 バイトの配列、136,728 候補 | 4.057 | 4.568 | 0.89 倍 |

格子の探索が 1 歩、辺交換が 1 案、盤面が小さい条件では、左側の方式をまず使います。
ビームは既存の `SimpleBeamSearch::step_each` と `TreeBeamSearch::step` で同じ 6 分岐、幅 64、32 層を 12 回実行し、各層の最高順位値を照合しています。中断の時計確認・重複排除は外しており、旧版と新版の速度差やコンテストの得点への効果は測っていません。

```sh
g++ -std=gnu++23 -O2 -DNDEBUG tests/bench_path_search.cpp -o /tmp/bench_path_search
/tmp/bench_path_search
```

## 次に試す候補

[複数頂点の同時変更と長い待機の圧縮](INTERVAL_AND_DELTA.md) を追加しました。従来の 2 点交換・時空間 BFS との使い分けも比較しています。

[変更前の辺コストの保存](LOCAL_REPAIR.md#変更前の辺コストを保存する) は採用率別に比較しました。1 人分の予約だけを外す案を含む [次の候補](ORDERED_ROUTES.md#次の候補) に優先順と検証方法をまとめています。

**木上ビームの共通接頭辞**。幅 64・6 分岐・120 層の[合成 2 例](../tests/profile_tree_prefix.cpp)では、全 `apply` のうち全候補で共有する接頭辞の再生は約 0.015% と 0.75% でした。幅 1 では約 91% ですが、この条件には単一路の探索も使えます。各層から根に戻る契約、途中停止、可変手数の未来層を維持するため、今回の木上ビームは据え置きます。

## 参考にする一次資料

- [Stern ほか、Multi-Agent Pathfinding: Definitions, Variants, and Benchmarks](https://arxiv.org/abs/1906.08291) は、頂点の衝突、すれ違い、追従、ゴール後に残るか消えるかを区別しています。このページの予約表は上の例で明記した組み合わせに限定しています。
- [Phillips と Likhachev、SIPP](https://publications.ri.cmu.edu/sipp-safe-interval-path-planning-for-dynamic-environments) は、通行できる時間区間を利用する考え方です。[実装と適用条件](INTERVAL_AND_DELTA.md#安全区間で経路を探す) に離散時刻での使い方があります。
