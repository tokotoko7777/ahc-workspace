# AHC025: Balancing by Balance

**本番と同じ5,000ケース・同じ相手での再採点で単独1位相当。** AtCoderには提出していません。

| 比較方法 | この実装 | eijirou | 差 |
|---|---:|---:|---:|
| 元の1,085人に追加し、1,086人全員を再採点 | 492,768,416,518 | 492,653,038,848 | +115,377,670 |
| 共通の1,084人に対して、比較する1人ずつを加える補助監査 | 493,036,820,140 | 492,832,027,444（公式公表値） | +204,792,696 |

[公式問題](https://atcoder.jp/contests/ahc025/tasks/ahc025_a)・[公式結果](https://atcoder.jp/contests/ahc025/results/json)・[公開ケース別得点](https://img.atcoder.jp/ahc_standings/ahc025/result.csv)・[整数化の係数](https://img.atcoder.jp/ahc_standings/usage.html)。全員同じケース・同じ相手集合の定義・係数10⁸を使用。絶対点は小さいほどよく、ケース順位点を公式方式で丸めた合計は大きいほどよい。非ACは順位点0で分母には含めた。第1行と、当時の参加者だけで計算された公式公表値を直接比較しない。

[再採点の要約](rank.json)・[同じ相手での補助監査](matched-field.json)。同じ入力の公式Rustテスタと独立整数採点が5,000/5,000で一致、最長1.245234秒。2位相当版に比べ順位点+2,097,421,708。D=2の364件は絶対点321勝16同27敗。D≥3の4,636件は対話まで同一。初回採否は別の328件・4方式で行った。補助監査は採否の設定には使っていない。

[全ケースの再採点資料と再現手順](https://github.com/tokotoko7777/ahc-workspace/tree/9476cec9ad468f356ad2b6b8d36272e0b54b4b3b/docs/ahc025-polar-residue/REPRODUCE.md)。

## 解法

[実装の読み物](METHOD.md)。D=2では、品を一つずつ袋へ入れず、品の束に差の符号を持たせて比較する。二つの束のどちらが大きいかは、重なりのない左右へ符号を移せば天秤の1問で分かる。差が小さくなるよう束を合わせた後、残り予算で小さい枝を厳密に調べる。D≥3の質問計画・再分割は従来版のまま。

## ビルド・確認

すべてリポジトリのルートから。GNU C++23。追加の最適化フラグやCPU命令セット指定は不要。

```bash
python3 -m unittest discover -s tests
python3 scripts/bundle.py problems/ahc025/main.cpp -o build/ahc025-submit.cpp
g++ -std=gnu++23 build/ahc025-submit.cpp -o build/ahc025-solver
```

`main.cpp` は検証済みの単一ファイルそのもの（SHA-256 `a040365864109aec4d063f9a13a16b5f5360aca14644517872844eb38d7db958`）。汎用部分は [比較だけで二分割するライブラリ](../../docs/LIBRARY_REFERENCE.md#比較だけで二分割する) にも置いてあります。提出ファイルには固定バージョンを展開済み。

[公式ツールZIP](https://img.atcoder.jp/ahc025/tNvZmDfV.zip)を展開し、`tools/` が見える状態で次を実行できます。入力の真の重さは、ソルバではなくテスタのみに渡します。

```bash
(cd tools && cargo build --release --locked --bin gen --bin tester)
mkdir -p build/ahc025-smoke
printf '7250035553101485688\n' > build/ahc025-smoke/seeds
tools/target/release/gen build/ahc025-smoke/seeds --dir build/ahc025-smoke --D 2
tools/target/release/tester ./build/ahc025-solver < build/ahc025-smoke/0000.txt
```
