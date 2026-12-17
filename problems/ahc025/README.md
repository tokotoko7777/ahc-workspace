# AHC025: Balancing by Balance

**本番と同じ5,000ケース・同じ相手での再採点で単独1位相当。** AtCoderには提出していません。

| 比較方法 | この実装 | eijirou | 差 |
|---|---:|---:|---:|
| 元の1,085人に追加し、1,086人全員を再採点 | 493,718,048,172 | 492,625,690,789 | +1,092,357,383 |
| 共通の1,084人に対して、比較する1人ずつを加える補助監査 | 493,959,953,696 | 492,832,027,444（公式公表値） | +1,127,926,252 |

[公式問題](https://atcoder.jp/contests/ahc025/tasks/ahc025_a)・[公式結果](https://atcoder.jp/contests/ahc025/results/json)・[公開ケース別得点](https://img.atcoder.jp/ahc_standings/ahc025/result.csv)・[整数化の係数](https://img.atcoder.jp/ahc_standings/usage.html)。全員同じケース・同じ相手集合の定義・係数10⁸を使用。絶対点は小さいほどよく、ケース順位点を公式方式で丸めた合計は大きいほどよい。非ACは順位点0で分母には含めた。第1行と、当時の参加者だけで計算された公式公表値を直接比較しない。

[再採点の要約](rank.json)・[同じ相手での補助監査](matched-field.json)。同じ入力の公式Rustテスタと独立整数採点が5,000/5,000で一致、最長1.246527秒。[前回のマージ版](https://github.com/tokotoko7777/ahc-workspace/pull/5)から順位点+949,631,654。絶対点は1,423勝3,576同1敗。今回の変更対象（3袋以上かつQ≥10N）以外の3,065件は対話まで同一。採否は先に固定した未使用292件・5方式で行った。補助監査は採否の設定には使っていない。

[全ケースの再採点資料と再現手順](https://github.com/tokotoko7777/ahc-workspace/tree/74b2da778d0180a021446cf204d332161bff7151/docs/ahc025-ford-auction/REPRODUCE.md)。

## 解法

[実装の読み物](METHOD.md)。D=2では、品を一つずつ袋へ入れず、品の束に差の符号を持たせて比較する。二つの束のどちらが大きいかは、重なりのない左右へ符号を移せば天秤の1問で分かる。差が小さくなるよう束を合わせた後、残り予算で小さい枝を厳密に調べる。D≥3かつQ≥10Nでは、[単品の整列](../../docs/LIBRARY_REFERENCE.md#比較予算つきの合併挿入法)で浮いた質問だけを、[複数品の組み替えを確かめる](MANY_BAGS.md)のに回す。それ以外の処理は前版のまま。

## ビルド・確認

すべてリポジトリのルートから。GNU C++23。追加の最適化フラグやCPU命令セット指定は不要。

```bash
python3 -m unittest discover -s tests
python3 scripts/bundle.py problems/ahc025/main.cpp -o build/ahc025-submit.cpp
g++ -std=gnu++23 build/ahc025-submit.cpp -o build/ahc025-solver
```

`main.cpp` は検証済みの単一ファイルそのもの（SHA-256 `9fe9db66d9043306314132781a10b39d702de7d168d9baa2625c7a5e7e8b091f`）。汎用部分は [比較だけで二分割するライブラリ](../../docs/LIBRARY_REFERENCE.md#比較だけで二分割する) にも置いてあります。提出ファイルには固定バージョンを展開済み。

[公式ツールZIP](https://img.atcoder.jp/ahc025/tNvZmDfV.zip)を展開し、`tools/` が見える状態で次を実行できます。入力の真の重さは、ソルバではなくテスタのみに渡します。

```bash
(cd tools && cargo build --release --locked --bin gen --bin tester)
mkdir -p build/ahc025-smoke
printf '7250035553101485688\n' > build/ahc025-smoke/seeds
tools/target/release/gen build/ahc025-smoke/seeds --dir build/ahc025-smoke --D 2
tools/target/release/tester ./build/ahc025-solver < build/ahc025-smoke/0000.txt
```
