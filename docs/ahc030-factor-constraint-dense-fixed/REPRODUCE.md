# 固定仕事の再現

公式 [AHC030問題](https://atcoder.jp/contests/ahc030/tasks/ahc030_a) と [v3ツール](https://img.atcoder.jp/ahc030/awGA15Om_v3.zip)、zip SHA256 `a4fb47c576734b848977db04cd61ce3192b57b15ff3e5fbea116a5fc64be7f7c`。Rustの公式ツールを展開し、Cargoで `gen` と `tester` を release ビルド。

```sh
sha256sum -c SHA256SUMS
bash reproduce.sh /absolute/path/to/gen /absolute/path/to/tester
```

新規genを再生成し、旧種とは被らない固定24種の入力SHAとメタデータを照合する。2種類の合法テープの全操作を公式/独立採点で検査して公開掘削テープを作る。C++23単体コンパイルで確認した診断器を通し、固定MITM、因子木、多項式、前後DP、独立Pythonを同一の公開応答で比較する。元の本番3,000件を再現するためのスクリプトではない。正式3,000の候補選定への流用はしない。固定仕事のCPU比と同時間の採否を混同しない。

- `evidence/input/`: 新規種、以前の種の除外一覧、メタデータと入力SHA。 `live-*` は次の開発試験用の別セットで、まだここでは採点しない。
- `evidence/tapes.tar.gz`: 公式対話48、掘削の公開テープ48、スコア・ハッシュ。新規生成入力そのものは種から再現。
- `evidence/{factor,constraint,dense}-audit.tsv.gz`: 固定533成分の判定、作業量、CPU。たとえば未完の理由2は切断状態の上限、1は作業/時刻。
- `evidence/independent-rescues.tsv` は29固有救出のPython整数検算、`evidence/query-value.tsv` は実応答の比較、`evidence/policy-control.tsv` は選択式の対照。
- `frozen/{strong,shadow,dense,mitm}.cpp` は[予定の同時間比較](PREDECLARED_DEV.md)で使う状態を固定した4単一ファイル。ここに現れる `run` や環境の実行ファイルには依存しない。

探索コードは元の `#pragma GCC optimize("O3")` を維持。追加のCPU命令セット等は使っていない。未完・不一致の実行を「順位を更新した」と置き換えない。
