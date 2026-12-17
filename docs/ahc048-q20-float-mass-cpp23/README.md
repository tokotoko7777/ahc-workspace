# AHC048：Q20の微量塗料を扱うC++23証明器（人工専用）
現行ソルバと分離。準備段階の凍結記録は `freeze-cpp-artificial.json`、その後に実行したC++23の結果は `RUN.stdout` と [人工結果](evidence/readback.json) に保存した。コンパイルと6人工は終了、公式採点器の実行・計時・自然ケース・採用は未実施。正式105位相当とmainは不変。
- 独立Python参照に対し、4件で数学整数と機械スコアの単一区間が一致。移送・容量1補充では微量の正の赤成分と体積ビットも確認。
- 丸めが変わり得る1件は拒否。非整数分割の1件は証明域外。旧完全出力の保存12件と、人工の厳密改善の選択1件を確認。
- 再現手順は [方法](METHOD_Q20_FLOAT_MASS_CPP_JA.md)。[前回の独立Pythonと人工マニフェスト](https://github.com/tokotoko7777/ahc-workspace/tree/9ddac4caa7806a03064dc472732b294b2a9c2edd/docs/ahc048-q20-float-mass-artificial) を使用。`evidence/full-replay.tar.gz` は今回の人工入力・人工操作・実ログだけ。`RUN_HASHES` は再生成可能な実行体と展開後のreadbackを指す。
