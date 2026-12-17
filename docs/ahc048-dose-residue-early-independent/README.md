# AHC048: 早期剰余DP、未使用58件では不採用

本番2,000件の基準ロックを開かず、[既存の本番116位相当](../ahc048-fractional-valves/)を維持する。[開発18件](../ahc048-dose-residue-early-dev/)で通過したソース・バイナリを変えず、公式ジェネレータで新規58件。既知7,333種（本番種、公開番号、既存試験）を除外。CPU6・排他で2.4秒、自然42＋高D8＋短T8。短Tは旧／早を追加2回ずつ実行。最終結果は206回、出力種別3、入力ごとの重複を除き94出力。全て合法、公式Rustと独立採点一致。最大壁2.482799秒、最大CPU 2.409056秒、早期DP最大41.978ms。14:39:49–14:48:04 JST。

| 内訳 | 強い旧／同計算の影 | 同じ実行の補正前 | 早期版 | 旧・影に対して |
|---|---:|---:|---:|---|
| 自然42 | 7,621,425 | 7,741,777 | 7,695,269 | +0.969%悪化、7勝34同1敗 |
| 高D8 | 899,149 | 899,149 | 794,249 | −11.667%、8勝 |
| 短T8 | 1,921,356 | 1,921,356 | 1,921,356 | 8同、反復の中央値も同 |
| 全58 | 10,441,930 | 10,562,282 | 10,410,874 | −0.297%、15勝42同1敗 |

小さい費用が良い。早期版の同じ実行内での比較は −151,408（−1.433%、14勝44同0敗、最大改善を除いても−125,655）。強い旧／影との比較は−31,056（最大改善を除いて−5,303）。**独立の採否は後者にも同時にかかり、総合0.5%、自然0.2%、最悪3%の基準を満たさない。** 事後の除外ややり直しで判定を置き換えない。前の[50ms予約版の48件不通過](../ahc048-dose-residue-independent/)もそのまま。

最大悪化の一例（K14、T59,650、D124）は40,913→162,294（+296.68%）。3腕の整数incumbentおよびその出力ハッシュは完全に同じ。旧／影は40,913の合法な分数案を補正前に保持、早期腕は分数候補を1案も取得せずDP試行0で整数へ戻った。したがって、ここで失ったのは「分数の最初の候補」であり、DPで補正した配合や増減した整数探索反復ではない。255ms共通の壁時間打切りで、どの分数構築段階が何ms掛かって越えたかまでは計っていない。短T8は全7腕×8で各ケース1種類の出力。最終・補正前・整数が全バイト一致、DP0。壁や反復数の違い自体はログに残っており、異なる試験での停止時刻や出力まで保証しない。

別案: まず低qの合法な候補を確実に保持し、それから細かくする。同時に、個々の弁を開け閉めしない連続列の構造を別の固定比較で検証する。今回の最大悪化ケースを使ったパラメータ調整・採否再試験は行わない。

## 再現

```bash
sha256sum -c SHA256SUMS
mkdir -p run stage bin official
curl -fsSL https://img.atcoder.jp/ahc048/lI5DXOAV.zip -o official/tools.zip
echo '109dae9526eb761204d32060e6c8ef791688809be9eea5d1d9821ff1e5c402eb  official/tools.zip' | sha256sum -c
unzip -q official/tools.zip -d official
cargo build --locked --manifest-path official/tools/Cargo.toml --release --bin gen --bin vis
tar -xzf results/inputs.tar.gz -C run
cp src/early_solver.cpp run/early_solver.cpp
cp src/*.py stage/
cp protocol/EARLY_INDEPENDENT_PROTOCOL.md stage/
grep -v '  bin/early_solver$' protocol/early-indep-frozen.sha256 | sha256sum -c -
g++ -std=c++23 run/early_solver.cpp -o bin/early_solver
flock -x /workspace/shared/ahc-matched-benchmark.lock taskset -c 6 \
  python3 -u stage/early_independent.py run/replay run/indep-early-natural \
  run/indep-early-high12 run/indep-early-high20 run/indep-early-short4 run/indep-early-short12
python3 src/early_independent_gate.py run/replay/score.tsv --protocol protocol/EARLY_INDEPENDENT_PROTOCOL.md
python3 src/early_independent_gate.py results/score.tsv --protocol protocol/EARLY_INDEPENDENT_PROTOCOL.md
```

時刻制限の走行結果は機械負荷で変わる。最後のコマンドは保存済み走行の
判定を再生する。生の出力は別保管。C++23単一ファイル・ソース内O3。
