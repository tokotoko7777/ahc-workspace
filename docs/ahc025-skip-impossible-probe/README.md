# AHC025：分かっている袋差から、無意味な二問目を省く

[公式問題](https://atcoder.jp/contests/ahc025/tasks/ahc025_a)。同じ実ケース・スコア行列との比較条件は [OFFICIAL_EVIDENCE.md](OFFICIAL_EVIDENCE.md)。競技提出ではなく研究。候補は `candidate.cpp`、旧11位相当は `incumbent.cpp`。実験版は `engine*.cpp` と [DEV_STATUS.md](DEV_STATUS.md) に分けた。読解を続けるなら [LESSON.md](LESSON.md)。

## 提案の中身

旧袋の荷重差をG、片方から移す重さをT、残差をC=G−Tとする。厳密改善にはTとCが同じ非ゼロ符号を持つことが必要十分。Gの正負が既知であれば、最初にT（またはC）の符号がGに反すると確定した時点で、残る項はGと同符号と分かる。2問目を投げず、残りQを別の交換へ充てる。2問とも必要なら、モデルが失敗しやすいと見積もる項を先に問い合わせる。**推定だけで交換を受理しない**。低中Qでも、開発で独立に効果が見えた3N≤Q<10NかつD≤7だけ変更する。

ある反復中に同じ二変量評価を繰り返すときの完全一致メモも対象範囲にだけ適用。固定仕事72件×3のCPU合計14.213973→14.080091秒（約0.94%減）、中央値は0.07083→0.07231秒で、明確な大幅高速化とはいえないが全出力は一致。高Qのアルゴリズム・定数は変更しない。

## 比較の読み方

- 中Qを優先した理由と変更範囲を決めた理由は別。中Qの過去同一ケースで首位との差が大きいことは着手順位の理由だけ。範囲は過去ケースを読まず、開発用の公式生成の自然126件でこの変更の対象内37件が旧5,679,530→5,459,639（最大改善を外しても−50,191）、ケース比の幾何平均0.776だったため固定。対象外89件へ無条件に適用したときは、強い旧増量版に比べ幾何平均1.017で効果が安定しなかった。
- 自然保留を含む判定は一部の形状だけを抜き出した入力ではなく全群の共通入力。対象内の絶対値、ケースの勝/同/敗、中央値、幾何比、最大改善除外を両旧対照に報告し、対象外は対話出力の完全一致を検査。採否基準は [PROSPECTIVE_GATE.md](PROSPECTIVE_GATE.md) に候補凍結前に記録した。
- 調整、保留、8種類の構造変更の数値を真正本番の参加者比較に混ぜない。順位を再集計できた場合は [OFFICIAL_RESULT.md](OFFICIAL_RESULT.md) に記録。

## 繰り返すコマンド

```bash
g++ -std=gnu++23 candidate.cpp -o candidate
g++ -std=gnu++23 incumbent.cpp -o incumbent
"$OFFICIAL_TOOLS"/target/release/tester ./candidate < in/0000.txt
# 各ゲートの条件を *-seeds.csv から公式genで生成し、入力ハッシュを確認。
python3 -B paired.py "$OFFICIAL_TOOLS" in cohort.csv comparisons.csv old=./incumbent candidate=./candidate
```

コンパイル時の外部-O3は不要（ソース内pragma）。実際の正式ベンチで使ったバイナリSHAは保留前 `frozen_scope.json` と真正前 `formal_freeze.json` に記録。正式テストができた際のコマンドは [OFFICIAL_RESULT.md](OFFICIAL_RESULT.md)。通常のテストでは対話を公式テスタだけでなく独立整数式でも再生する。

ライブラリ欄: 袋順から第二比較の符号が決まる部分は、分割設計の便利な代数則として説明を [LESSON.md](LESSON.md) に追加した。二変量価格キャッシュは速度差が小さかったので汎用ヘッダを増やさない。
