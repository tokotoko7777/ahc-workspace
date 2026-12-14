# AHC075: Testcase Generation

**現在の入口：[完全一致を保証する切替カード構成](exact_layers/README.md)。** このページはそれ以前の近似実験と、固定59枚の探索の記録です。

[公式問題](https://atcoder.jp/contests/ahc075/tasks/ahc075_a) · [公式配布ツールと100件](https://img.atcoder.jp/ahc075/TfcMFUKQ.zip) · [読んで次の手を考える](../../docs/AHC_PLAYBOOK.md#ahc075-exact-layers)

60枚のうち、最初の `m` 枚は `1,2,4,…`。部分和が `0..2^m−1` に1通りずつ分布する。
高位側は重み `b,c` の2群。各群から `i,j` 枚選べば、シフトは `ib+jc` で通り数は二項係数の積。
`x=k+1` とすると各シフトの寄与は `mult*clamp(x-shift,0,2^m)`。折れ点で傾きだけを更新し、目標を跨ぐ区間の整数境界2点を調べる。0あるいは1種類の高位だけに絞った版を対照とし、後者と同じ候補をすべて残して2群を追加した。

## 計測

| 集合 | 1群 | 2群込み | 改善／悪化 | 完全一致（2群込み） | 2群最大秒 |
|---|---:|---:|---:|---:|---:|
| 公式配布100件（seed 0〜99） | 2,325,930 | 2,523,354 | 81／0 | 0 | 0.062318 |
| 凍結後の独立生成150件（Python seed 750212） | 3,475,496 | 3,764,842 | 118／0 | 0 | 0.073314 |
| 境界13件 | 2,054,348 | 2,167,360 | 3／0 | 10 | 0.036668 |

全出力で60枚と閾値の範囲を検証。独立の[和ごとのC++ DP](count.cpp)で部分集合数を計算し、Pythonで `ceil(log2(v^scale)) = bit_length(v^scale−1)` を用いて整数丸めまで再現。Rust公式visの実行は未実施。本番の150件とは別入力なので、順位・1位との点数比較は未判定。実行時間は同じローカル環境での起動込み経過時間。境界集合は一様分布のスコアとは別集計。

## 再現

`TOOLS` は公式ZIPを展開した `tools` のパス。ZIP SHA-256 `c33b788945d4779d5a0903956b96b68e76f5ed3db18f705345dbbba82392cd14`。リポジトリのルートから実行。

```sh
mkdir -p build
g++ -std=c++23 -DAHC075_ONE_GROUP problems/ahc075/main.cpp -o build/ahc075_base
g++ -std=c++23 -DAHC075_NO_SPLIT problems/ahc075/main.cpp -o build/ahc075
g++ -std=c++23 problems/ahc075/count.cpp -o build/ahc075_count
python3 problems/ahc075/benchmark.py build/ahc075_base build/ahc075 build/ahc075_count "$TOOLS/in" > build/ahc075_comparison.csv
```

## 別案：最後の1枚を変数にして厳密に探す

最後の1枚を外した累積 `F(t)` を固定し、`F(k)+F(k−w)=S` を考える。2変数が区分線形の各区間に入ると仮定すれば、整数の一次方程式に落とせる。[別案の実装](exact_pair.cpp)は、区間それぞれで `ax+by=d` を拡張Euclidで解き、解の整数パラメータ区間に `1≤x−y≤2^20` と閾値の範囲を交差させる。固定の59枚が同じなら、判定だけでなく最小kも正確。
 
- 小問題160構成、23,296目標で、k・最後の重みの全組合せと部分集合全列挙に完全一致（5,185可）。
- [検証結果](exact_results.csv)：公式配布 **0/100**、別の新規一様乱数 **0/150**（Python seed 75404）、人工境界 **8/9** で厳密一致。成功8件は独立DPで確認。通常入力を改善できず、不採用。最大0.075039秒。
- 失敗の理由を探索回数の不足とみなさない。この試作の固定59枚は48通り。各組で動かせる `k,w` は最大 `2^40` 組だから、48種全部を完璧に調べても、表現できる `S` の種類は高々 `48×2^40`。一様な `2^60−1` 種の約 **0.00458%以下**しか覆えない。250件で0件は不思議ではない。この上限は固定族に対するもので、全般的なAHC075の不可能性ではない。
- 次は二枚以上を独立に動かす、固定族の選択肢を指数的に増やす、または同じ構成の内部で重みを組織的に持ち替え、表現可能な値を先に小規模で数える。自由度が増えるだけでは十分条件にならない。この系統は不採用。その後の公式Wasm照合は下記を参照。

```sh
g++ -std=c++23 problems/ahc075/exact_pair.cpp -o build/ahc075_exact
./build/ahc075_exact --self-test
python3 problems/ahc075/benchmark_exact.py build/ahc075_exact build/ahc075_count "$TOOLS/in"
```



## 採用：同じ重みの2枚を逆向きにずらす

最後の1枚だけを完全一致に使う案とは別に、近似誤差を詰めた。閾値は固定し、等しい重み `w,w` を `w−d,w+d` にする。2枚とも取る場合と取らない場合は変わらない。残り58枚の累積を `F` とすると、差分は
`F(k−w+d)+F(k−w−d)−2F(k−w)`。一次式の区間内では差分0。両方向の折れ点を `d` に移し、各区間の両端と目標を跨ぐ整数位置を調べれば、固定した初期解・選んだ同重みペアに対して最適な `d` を得る。改善しない場合は `d=0` を残す。

| 集合 | 元の2群 | 分割後 | 改善／悪化 | 完全一致 |
|---|---:|---:|---:|---:|
| 公式配布100件 | 2,523,354 | **2,880,812** | 50／0 | 0 |
| 未使用の公式生成150件（seed 75428000〜75428149） | 3,767,389 | **4,290,987** | 63／0 | 0 |

`k` は全件同じ。250入力×2方式の全500出力で、公式WebビジュアライザのWasmと独立DP・整数採点が一致。配布100件はWasm生成器でも同一入力であることを照合。初回の表は別実験のまま。新しい配布100件の実測最大は0.120秒未満（プロセス起動込み、配布の一部は別ベンチと重なったため厳密な速度比較には使わない）。本番ケース・順位の比較ではない。依然として、近似点の改善は完全一致と別です。

[ケース別ログ](compare_split_official.csv) · [Wasm照合](benchmark_wasm.mjs) · [合法な全dを一つずつ試す独立DP](split_test.cpp)（小問題1,500構成、23,264試行）

```sh
P=problems/ahc075
mkdir -p build
g++ -std=c++23 "$P/main.cpp" -o build/ahc075
g++ -std=c++23 -DAHC075_NO_SPLIT "$P/main.cpp" -o build/ahc075_no_split
g++ -std=c++23 "$P/count.cpp" -o build/ahc075_count
g++ -std=c++23 "$P/split_test.cpp" -o build/ahc075_split_test
./build/ahc075_split_test
curl -fsSL https://img.atcoder.jp/ahc075/TfcMFUKQ.js -o build/ahc075_vis.mjs
curl -fsSL https://img.atcoder.jp/ahc075/TfcMFUKQ_bg.wasm -o build/ahc075_vis.wasm
node "$P/benchmark_wasm.mjs" build/ahc075_vis.mjs build/ahc075_vis.wasm "$TOOLS/in" build/ahc075_no_split build/ahc075 build/ahc075_count
```

Node 24.24.0で確認。取得時の公式ファイルSHA-256は JS `364cf345d3c7336995487dfaaaffba11e6954199afa3f7383ef4c65a5aed3dbf`、Wasm `bb2b194ec962dd67e010cf9f3639621966dfcc1a7112c7c47e5bb147b2d1dc30`。
