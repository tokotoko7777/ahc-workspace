# AHC048: 固定枠を先取りしない分数補正、開発18件

**開発の事前基準はすべて通過。本番は116位相当を維持し、公式2,000件は未実行。** 前候補の[新規48件不通過](../ahc048-dose-residue-independent/)を取り消さない。今回は既存の50ms予約と、早期に補正して実消費時間だけ整数探索から引く方式を分けた。両方とも同じ2.4秒上限。早い2腕は分数案が取れた場合だけ、最大45msで剰余DPを試す。整数解、変更前の分数解、その2つの最良、実際の最終出力を混同しない。整数枝が通常と同じ候補列で動く根拠は[11件・66政策の固定検証](../ahc048-integer-trace-control/)。

| 新規公式gen | 件数 | 強い旧／計算だけの影／同一実行での補正前 | 早期補正後 | 改善 / 同点 / 悪化 |
|---|---:|---:|---:|---:|
| 自然 | 12 | 1,756,935 | 1,750,708 (−0.354%) | 4 / 8 / 0 |
| 高D | 3 | 298,402 | 267,266 (−10.434%) | 3 / 0 / 0 |
| 短T | 3 | 690,766 | 690,766 | 0 / 3 / 0 |
| 全件 | 18 | 2,746,103 | 2,708,740 (−1.361%) | 7 / 11 / 0 |

原価の小さい方が良い。最大改善15,323を除いても22,040改善。強い旧と計算だけの影は全18件で最終出力がバイト一致。50ms予約版と早期版も全18件でそれぞれ3出力がバイト一致。注入18,832→18,808、総操作272,771→272,395。この開発結果では、改善はDP採用の効果で、**50ms予約の廃止自体による得点改善は観測されなかった**。全ケースの整数最終出力も4腕で同一。整数完走政策は全件平均192.44（50ms予約）→195.44（早期）だが、得点差にはつながらなかった。最大実測壁2.459092秒、CPU最大2.400104秒、早期DPの実消費最大40.942ms。

短Tは全3件、各4腕に旧・早期の再実行を追加した計18本で、入力ごとに最終・同実行対照・整数出力の全バイトが一致。分数構築なし、DPは0件。完走した政策数や壁時間（短T全体2.327〜2.384秒）は変動しており、別実行での停止政策が常に一致するわけではない。この結果は過去の短T悪化の原因を確定しない。**78回の各3出力**を検査し、同じ入力の同一バイト列をまとめた33種がすべて公式Rust＋独立再生で一致。

次は新しい未使用の自然・高D・短Tで、同一実行と別実行の両方を比較する。独立基準を通過するまで本番・順位の表示を変更しない。別構造（連続列の一括払い出し）はこの候補と採否を混ぜない。

## 再現

```bash
sha256sum -c SHA256SUMS
mkdir -p run bin official
curl -fsSL https://img.atcoder.jp/ahc048/lI5DXOAV.zip -o official/tools.zip
echo '109dae9526eb761204d32060e6c8ef791688809be9eea5d1d9821ff1e5c402eb  official/tools.zip' | sha256sum -c
unzip -q official/tools.zip -d official
cargo build --locked --manifest-path official/tools/Cargo.toml --release --bin gen --bin vis
tar -xzf results/inputs.tar.gz -C run
cp src/early_solver.cpp run/early_solver.cpp
sha256sum -c protocol/early-frozen.sha256
g++ -std=c++23 src/early_solver.cpp -o bin/early_solver
flock -x /workspace/shared/ahc-matched-benchmark.lock taskset -c 6 \
  python3 -u src/early_timed.py run/replay run/early-natural run/early-high12 \
  run/early-high20 run/early-short4 run/early-short12
python3 src/early_gate.py run/replay/score.tsv --protocol protocol/EARLY_PROTOCOL.md
python3 src/early_gate.py results/score.tsv --protocol protocol/EARLY_PROTOCOL.md
```

ログの時刻と反復回数は機械負荷に依存する。上の最後のコマンドは保存結果の判定を完全再生する。試験に使ったソースは `fb0359bdbbdaf2de87dff166e9be92eb1227fc00d975827aff3c9faac867a4c2`、当時のバイナリは `9f04eefc210b27fd947568365d6c2f33381e0b5f4f53d9ad02a5159e0cae4a`。結果表は最終・補正前・整数の3ハッシュを記録。圧縮した生出力は別保管。

生出力アーカイブは `ahc048-dose-residue-early-dev-raw.tar.gz`（SHA256 `0dcd77eb8a877a63c7c06964ee0d5e70c42d34288452e0ea7a62256a8e6aeb4c`）として別保管した。
