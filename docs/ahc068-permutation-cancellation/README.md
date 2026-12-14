# AHC068: 構築済みの交換列を、置換を保ったまま短くできるか

[公式問題文](https://atcoder.jp/contests/ahc068/tasks/ahc068_a) · [固定した基準ソルバ](https://github.com/tokotoko7777/ahc-workspace/tree/02a539aa8e143b7e5f56313c4c1f7235bab8c9be/problems/ahc068) · [読み物](../AHC_PLAYBOOK.md)

時間順が `A,M,B` のとき、両端が自分自身を逆操作とする半分交換なら
`B M A = M` と `B = M A M⁻¹` は同値。交換ペアを中間の置換で移し、
後ろの交換ペアと照合する。ペア数も同じなら、別の場所・形の長方形でも相殺できる。
窓は右端まで最大8手先。削除したら最大8手戻り、先に成立した組から消す。
`equal` は同じ長方形だけ、`full` は任意の長方形を使う。両方走らせた
`best` は短い方。より強い判定が、貪欲の順序次第で常に優れるわけではない。

| 対象 | 原本の合計手数 | equal | full | best | best改善件数 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 4×4合成600列（各100手） | 60,000 | 56,828 | 55,898 | 55,896 | — |
| 公式配布100件 | 140,941 | 140,941 | 140,941 | 140,941 | 0 |
| 公式生成100件（68791600～68791699） | 141,973 | 141,973 | 141,973 | 141,973 | 0 |

合成の600列すべてで、削除前後の置換を独立リプレイして一致。
`full` は `equal` に309勝・290分・1敗。公式200ケース（600出力）は、
内部の壁・長方形・最終盤面を独立リプレイし、公式Wasmの得点と一致。
基準・両短縮版の得点は、配布100件で620,786,380、生成100件で619,883,474。
本番の相対得点や順位との比較ではない。起動込みの最大計測は
基準22.871 ms、`equal` のパス36.175 ms、`full` のパス39.769 ms。
短縮ゼロなので既定版に入れない。列を途中で組み直す探索に使うなら別途評価する。
[ケース別の結果](results.csv)。

## 再現

リポジトリルートで実行する。基準版のソースはGitの別コミットから取得する。
`cancel.cpp` は問題入力ではなく、基準ソルバが出した**操作列**を標準入力に取る。
実際の盤面・柵と照合するのはベンチ側。

```sh
set -eu
repo=https://github.com/tokotoko7777/ahc-workspace.git
d=$(mktemp -d)
p="$PWD/docs/ahc068-permutation-cancellation"
git clone --single-branch --branch codex/ahc068-collateral-wide-swaps-20261121 "$repo" "$d/source"
git -C "$d/source" checkout --detach 02a539aa8e143b7e5f56313c4c1f7235bab8c9be
g++ -std=c++23 -O3 "$d/source/problems/ahc068/main.cpp" -o "$d/solver"
g++ -std=c++23 "$p/cancel.cpp" -o "$d/cancel"
cd "$d"
curl -fsSL https://img.atcoder.jp/ahc068/FCpa2O61.zip -o official.zip
unzip -q official.zip
curl -fsSL https://img.atcoder.jp/ahc068/FCpa2O61.js -o vis.mjs
curl -fsSL https://img.atcoder.jp/ahc068/FCpa2O61_bg.wasm -o vis.wasm
node "$p/benchmark.mjs" vis.mjs vis.wasm tools/in solver cancel > results.csv
```

使用したSHA-256（順にZIP、JS、Wasm）:
`c94738149945314ed425ef736f8b1605b0c6838b20a07e2df8aff4a12c71b78c`、
`4460997b3f569f575050243c2d8adf319cf84532970f9fe3ee7bfeb22a1f5cce`、
`003aa1d5c176f5379f5cddc17f22f6b7b02ed99a5ce452917af4647dd7e02264`。
