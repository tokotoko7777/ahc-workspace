# AHC048: 連続列を使う5腕の開発比較

**細配合は開発の事前基準不通過。本番116位相当を維持、公式2,000件は未開封。**
[固定配合での物理差](../ahc048-contiguous-dose-strip-fixed/)を、同じ総時間
2.4秒・CPU6・排他で、公式gen新規20件（自然10・高D3・短T3・中T高色4）に
広げた。全100実行の最終・補正前・整数の各出力を確認し、入力内の同一バイトを
まとめた47種すべて公式Rust＋独立再生一致。最大壁2.404517秒。
14:57:06–15:01:07 JST。

| 腕 | 絶対費用 | 操作 | 注入 | 強い旧からの改善/同点/悪化 |
|---|---:|---:|---:|---:|
| 強い旧 | 3,397,016 | 307,369 | 20,560 | 比較元 |
| 同じ配合を連続列で再描画 | 3,223,340 | 141,234 | 20,414 | 11 / 9 / 0 |
| 粗いq3の合法分数を先行 | 3,223,773 | 141,241 | 20,414 | 10 / 10 / 0 |
| 細配合を計算して捨てる影 | 3,224,438 | 141,221 | 20,393 | 10 / 9 / 1 |
| 細配合を採用 | 3,159,030 | 141,851 | 20,397 | 10 / 8 / 2 |

同配合置換の費用は旧比−5.11%、最大改善1件を除いても103,676減。
実際に用いた出力の操作は−54.05%。同じレシピに対する計数だけなら、
分数候補を完了した10件の286,839→120,711操作。粗いq3は対象全20件で
完成したが、この比較で最終採用を増やす効果は出ていない。

細配合は影に−2.03%（2勝17同1敗、最大改善除外−14,936）、同一実行の
補正前に−2.26%（2勝18同0敗、最大改善除外−22,595）。両方とも事前基準の
4勝未達。改善2件は中T層（538,416→465,349、−13.57%）のq5採用。
高D3は影と同点、短T3も全腕同点。自然10は影より+0.428%で上限0.25%を
超えた。最大悪化は259,019→266,678（+2.957%）、分数採用はなく両者の
整数探索が別実行で異なる出力になった。段階所要時間をこれだけから断定しない。

追加の細配合計算には180msの**目標打切り**を設定したが、KD木構築は非割込みで、
実消費が180msを越えたのは候補・影各6/20、最大は候補300.269ms・影273.530ms。
開始から430msの目標についても、記録した前段3工程の和だけで各3/20が超過した。
総実行時間は守ったが、短時間枠まで守ったとはしない。固定した採否基準を書き換えず
不通過。次はこの計算をいったん切り離し、同じ配合の再描画だけを新規未使用で検証。
同配合置換の数字も開発値のみで、独立通過や順位の主張ではない。

## 再現

```bash
sha256sum -c SHA256SUMS
mkdir -p run stage bin official
curl -fsSL https://img.atcoder.jp/ahc048/lI5DXOAV.zip -o official/tools.zip
echo '109dae9526eb761204d32060e6c8ef791688809be9eea5d1d9821ff1e5c402eb  official/tools.zip' | sha256sum -c
unzip -q official/tools.zip -d official
cargo build --locked --manifest-path official/tools/Cargo.toml --release --bin gen --bin vis
tar -xzf results/inputs.tar.gz -C run
cp src/strip_timed_solver.cpp run/
cp src/{strip_timed.py,strip_timed_gate.py,replay_bits.py} stage/
cp protocol/STRIP_TIMED_PROTOCOL.md stage/
grep -v '  bin/strip_timed_solver$' protocol/strip-timed-frozen.sha256 | sha256sum -c -
g++ -std=c++23 run/strip_timed_solver.cpp -o bin/strip_timed_solver
flock -x /workspace/shared/ahc-matched-benchmark.lock taskset -c 6 \
  python3 -u src/strip_timed.py run/replay run/stripdevnat run/stripdevhigh12 run/stripdevhigh20 \
  run/stripdevshort4 run/stripdevshort9 run/stripdevmid20 run/stripdevmid13
python3 src/strip_timed_gate.py run/replay/score.tsv
python3 src/strip_timed_gate.py results/score.tsv
```

時間・反復回数は機械負荷で変わる。最後のコマンドは保存済み走行の判定を再生。
生出力は別保管、全3出力のSHAを比較表に保存。C++23単一ファイル・ソース内O3。

全出力を含む別保管アーカイブは `ahc048-contiguous-dose-strip-timed-raw.tar.gz`、SHA256 `a0f8900b2b35b722ac5a717053df4ac76b38c07fdc3053cb928fe17a59788a6e`。こちらにはソース、全ケース明細、基準、判定、再現コマンドを収録。
