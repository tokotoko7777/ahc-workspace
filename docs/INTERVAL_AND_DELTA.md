# 複数頂点の差分評価と安全区間探索

[部品の索引](../library/README.md) · [時空間 BFS と予約表](PATH_SEARCH.md#時空間-bfs) · [実測した使い分け](#同じ入力での比較)

| やりたいこと | 直下の `main.cpp` に貼るヘッダ | その下に書くもの |
|---|---|---|
| 複数点の色や割当を一度に変える | [edge-batch-delta.hpp](../library/edge-batch-delta.hpp) | [辺の採点と変更案](#複数頂点を同時に変更する) |
| 通路が開くまで長く待つ | [safe-interval-path.hpp](../library/safe-interval-path.hpp) | [隣接リストと通行禁止の時間帯](#安全区間で経路を探す) |

どちらもヘッダ全文と対応する例を順に貼ると GNU C++23 で動きます。別ヘッダや Python は不要です。

## 複数頂点を同時に変更する

隣り合う 2 点の色が異なる辺の本数を増やす例です。中央の 2 点を反転すると、異色の辺が 1 本から 3 本になります。

```cpp
#include <iostream>
int main() {
    // TODO 1 固定の辺と現在の値を用意
    EdgeBatchDelta g(4, {{0,1}, {1,2}, {2,3}});
    std::vector<int> x{0,0,1,1};
    // TODO 2 辺 1 本の得点と、(頂点, 新しい値) の列を作る
    auto cost = [](int /* id */, int a, int b) { return a != b; };
    std::vector<std::pair<int,int>> edits{{1,1}, {2,0}};
    // TODO 3 差は新−旧。採用するときだけ更新
    auto d = g.delta(x, edits, cost);
    if (d > 0) g.apply(x, edits);
    std::cout << d << ' ' << x[1] << ' ' << x[2];  // 2 1 0
}
```

- 得点は **各辺の寄与の総和**。`cost(id, a, b)` は辺番号と両端の値だけに依存させます。向きは入力順です。辺ごとの固定係数は id で参照できます。途中の差と集計も `long long` に収めます。
- 頂点と辺は 0 始まり。`x` と `edits` は別々のランダムアクセス列で、新値は `x` と同じ型を使います。**同じ頂点は最後の指定を採用**。交換するなら両方の新値を変更前の配列から取ります。空の変更は差 0 です。
- 両端を変更した辺は始点側だけで採点します。自己ループは 1 回、平行辺は別々に数えます。前回の添字を再利用しても、添字が今回の範囲内で頂点番号も一致するときだけ有効です。`delta` は `x` を変更せず、内部の作業配列を再利用します。再帰・並行評価では別インスタンスを使います。
- 前処理・記憶 O(V+E)。変更指定が K 個のとき差分は O(K + 指定した各頂点の次数の総和)、反映は O(K)。辺を追加・削除したら作り直します。
- 辺 1 本の採点が重く、棄却が多い場合は、同じヘッダの [変更前の辺コストを保存する方法](LOCAL_REPAIR.md#変更前の辺コストを保存する) も試せます。
- 2 点の交換だけなら [EdgeSwapDelta](../library/edge-swap-delta.hpp) が短く書けます。同じ対象を何回覆っても 1 回だけ加点する場合は [CoverageCounter](LIBRARY_REFERENCE.md#coveragecounter) が適します。

## 安全区間で経路を探す

一本道 0→1→2。時刻 5 に出発でき、頂点 1 は時刻 90 まで閉鎖、0→1 は出発時刻 90〜98 が禁止です。頂点 0 で時刻 99 まで待機し、100 に 1、101 に 2 に着きます。

```cpp
#include <iostream>
int main() {
    // TODO 1 グラフと扱う最終時刻を決める
    std::vector<std::vector<int>> adj{{1}, {0,2}, {1}};
    SafeIntervalPath p(3, 200);
    // TODO 2 閉鎖を両端込みで指定。辺は出発時刻
    p.block_vertex(1, 0, 90);
    p.block_edge(0, 1, 90, 98);
    // TODO 3 始点、終点、開始時刻、締切、到着下限
    auto path = p.find(adj, 0, 2, 5, 150, p.goal_from(2));
    if (path.empty()) return 1;
    p.block_path(path);  // 居残りを含めて予約し、次の人を計画
    auto other = p.find(adj, 1, 0, 99, 100);
    std::cout << path.size() << ' ' << path.back().last << ' ' << other.empty();
    // 3 101 1。時刻 99 に逆方向の 1→0 は使えない
}
```

### 使える条件

1. **同じ頂点に居続けられる間は自由に待てる**こと。移動は有向辺 1 本につき 1 時刻です。待機に燃料を使う、待てない、通行条件が移動履歴で変わる場合は [時空間 BFS](PATH_SEARCH.md#時空間-bfs) で必要な情報を状態に追加します。
2. 絶対時刻は 0〜T、T は `INT_MAX` 未満です。頂点は 0 始まりで、辺の出発時刻は 0〜T−1。頂点閉鎖も辺閉鎖も両端を含みます。`block_edge(u,v,l,r)` は u→v だけに作用し、u と v は異なる必要があります。重複・隣接した閉鎖区間は統合します。
3. `find` の結果は `Stay{vertex, first, last}` の列。各区間の最終時刻に出発して次の時刻に隣へ着きます。`path.back().last` が到着時刻です。始点閉鎖や締切超過を含め、到達不能なら空。締切ちょうどは許可します。始点と終点が同じときも到着下限を守り、必要なら外に出て戻ります。
4. 到着後に消える場合は `find` の下限を省いて `block_path(path, false)`。居残る場合は `goal_from(goal)` を下限にし、`block_path(path)` を使うと表の最終時刻 T まで残ります。締切が T より前でも居残りを検査できます。下限より早くゴールを通過することは許します。
5. `block_path` は各滞在先と**逆方向の移動**を閉じます。制約を足す操作で、既存の予約との衝突や辺の存在は判定しません。外部で作った経路の衝突を検査してから登録するなら [PathReservations](PATH_SEARCH.md#時空間-bfs) を使います。先に計画した人を固定するので、全員同時の最適性は保証しません。
6. 毎時刻の頂点が必要なら `auto vertices = p.expand(path);`。長い待機を圧縮したまま使えば、時刻 10 億でも 10 億要素の配列は不要です。

### 早い到着だけでよい理由

[SIPP の考え方](https://publications.ri.cmu.edu/sipp-safe-interval-path-planning-for-dynamic-environments) を離散時刻で使います。同じ頂点の連続した空き区間では、早く着いた経路が遅い経路の時刻まで待てます。そこで 1 区間に最早到着を 1 つだけ記録し、到着時刻の小さい順に確定します。閉鎖を挟んだ区間は別状態です。

隣の区間に入れる最初の時刻から調べ、出発禁止に当たればその禁止区間が終わる翌時刻まで飛ばします。現在地を出られる期限と、移動先に入れる期限の両方を確認します。到着下限を満たす最初の開放時刻にゴールできれば、それより早い解はないので探索を終了します。

登録区間 B 個、安全区間 S 個なら、制約追加後の初回に O(V + B log(B+1)) で再構築します。通常のハッシュ表の平均計算量を仮定しています。
各探索で、確定した状態の出辺の延べ本数を A、実際に調べる移動先区間の総数を C とすると、二分探索と優先度付きキューで O((A+C+1) log(V+B+A+C+2)) が目安です。再探索時に前回触れた状態だけ初期化します。
記憶はグラフを除き O(V+B+S+C)。経路の圧縮復元は移動回数に比例し、毎時刻への展開だけは待機時間にも比例します。予約が毎時刻変わると S や C が大きくなります。

## 差分版の焼きなましに組み込む

1. [edge-batch-delta.hpp](../library/edge-batch-delta.hpp) の全文、その下に [焼きなまし差分版](../template/sa/delta.cpp) の全文を貼ります。
2. `#error` から `struct Problem` の末尾までを下で置き換えます。探索部はそのままです。
3. 入力は N（1 以上）、M、次に 0 始まりの辺 M 本です。毎回 2 点を反転し、異色の辺を増やします。この近傍は色 1 の点数の偶奇を変えられないので、問題によっては 1 点の反転も混ぜます。

```cpp
struct Problem {
    using Score = long long;
    using State = std::vector<int>;
    using Move = std::vector<std::pair<int,int>>;
    int n;
    std::vector<std::pair<int,int>> edges;
    std::optional<EdgeBatchDelta> g;
    bool read_input() {
        int m;
        if (!(std::cin >> n >> m)) return false;
        edges.resize(m);
        for (auto& [u,v] : edges) std::cin >> u >> v;
        g.emplace(n, edges);
        return true;
    }
    State make_initial_state() const { return State(n, 0); }
    Score full_score(const State& x) const {
        Score score = 0;
        for (auto [u,v] : edges) score += x[u] != x[v];
        return score;
    }
    bool can_search(const State&) const { return n > 1; }
    std::optional<Move> propose_move(const State& x, std::mt19937_64& rng, double) const {
        int a = rng() % n, b = (a + 1 + rng() % (n-1)) % n;
        return Move{{a, 1-x[a]}, {b, 1-x[b]}};
    }
    std::optional<Score> evaluate_move(const State& x, const Move& m) const {
        return g->delta(x, m, [](int, int a, int b){ return a != b; });
    }
    void apply_move(State& x, const Move& m) const { g->apply(x,m); }
    void print_answer(const State& x) const {
        for (int v : x) std::cout << v << ' ';
        std::cout << '\n';
    }
};
```

入力 `4 4 0 1 1 2 2 3 3 0` で、`-DAHC_VERIFY` を付けてビルドし `./solver 500` とすると、500 試行分の差を全再計算と照合できます。交互に塗った完成解の得点は 4 です。

## 同じ入力での比較

倍率は比較元の時間を追加部品の時間で割った値です。**1 より大きければ追加部品が速い**条件です。合成入力を使い、各候補の差分と各探索の到着時刻を全件照合しました。

### 書き換える頂点数

20×20 の縦横がつながる格子（400 頂点、800 辺）。同じ状態から異なる頂点 K 個を選び、値を巡回させる 4,096 案を試します。比較元は変更前の総和を保持し、状態をコピーして変更後の全辺を採点します。グラフの構築は計測外です。

| K | 2 | 4 | 8 | 32 | 48 | 64 | 128 | 400 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 全再計算に対する倍率 | 30.82 | 17.30 | 8.99 | 1.82 | 1.15 | 0.80 | 0.32 | 0.31 |

K=48 は 0.95〜1.18 倍で逆転があり、K=64 では毎回全再計算が優勢でした。2 点交換専用版との比較は 1.04 倍（0.97〜1.22 倍）です。2 点専用コードを速度目的で一律に置き換える根拠はありません。高次数の頂点が混じる場合は K が小さくても触る辺数を数えて判断します。

### 予約と待機の長さ

10×10 格子で上端から右下へ。ゴールが開く時刻を G、最終時刻を G+24 とし、予約を固定して 1 回または 30 回照会します。疎な条件は 1 人が 12 時刻ごとに移動し、密な条件は 16 人が毎時刻移動します。どちらも同一の滞在先・時刻列をあらかじめ各入力形式で用意し、予約構築と経路の時刻列への展開を含めて測定しました。

| G | 0 | 16 | 24 | 32 | 64 | 128 | 256 |
|---|---:|---:|---:|---:|---:|---:|---:|
| 疎・30 回 | 0.88 | 1.25 | 2.15 | 3.01 | 6.60 | 14.80 | 27.94 |
| 密・30 回 | 0.11 | 0.13 | 0.22 | 0.35 | 0.66 | 0.99 | 1.47 |
| 疎・1 回 | 1.03 | — | — | — | — | 11.09 | 18.20 |
| 密・1 回 | 0.17 | — | — | — | — | 0.54 | 0.54 |

比較元は `SpaceTimeBfs` と `PathReservations` です。30 回のとき、疎な予約では G=16 付近、密な予約では G=128 付近で測定ごとに優劣が変わりました。密な予約で 1 回しか使わない場合は、G=256 でも時空間 BFS が速い結果です。制約を毎回追加する場合も安全区間の再構築費用を含めて比較してください。表の横線は未計測です。

### 再現

[比較コード](../tests/bench_interval_delta.cpp) を AMD EPYC 9V74 の 1 コア、GCC 14.2 で実行。予熱後、順序を交互にして各 8 回の時間の中央値から倍率を出し、これを 3 組繰り返した倍率の中央値です。固定した合成条件の測定値で、過去問の点数は計測していません。

```sh
g++ -std=gnu++23 -O2 -DNDEBUG tests/bench_interval_delta.cpp -o /tmp/bench_interval_delta
for i in 1 2 3; do /tmp/bench_interval_delta; done
```

[次の候補と木上ビームの調査](PATH_SEARCH.md#次に試す候補) · [部品の索引](../library/README.md)
