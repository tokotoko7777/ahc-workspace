# AHC023: 二作物を外す証人と、収穫時相を揃える束

独立研究記録です。[AHC023公式問題](https://atcoder.jp/contests/ahc023/tasks/asprocon10_a)を、自作解と公式採点・生成器だけで再研究しました。研究前の本番同一2,000件の最良は **1,614,347,600点・52位相当**、首位 sugim48 **1,782,120,500点**。今回のステータスは `FORMAL_STATUS.txt`。公式順位と新規生成入力上の点は同一条件でなければ比較していません。

## 何を試したか

- 二作物を除去した同じ組で植付・収穫端点の両方に届くか、空き連結成分へ縮めて調べる。端点を通れても全期間合法とは限らず、途中の通路をふさがないことを別に確認。除いた二作物の失点を引き、救出も実際に置けた場合だけ加点しました。
- 一斉植付、一斉収穫、二波の植付、門を先に置く構築、条件付きの片入口版、元の固定木から外れた道も同時に評価する縮約を比較。同期の採用は同じ領域を普通に詰め直す強い逐次対照に勝つことが条件です。
- 旧の証人フェーズで何度も走査した植付日を索引化し、出力が同じ固定仕事と、その速度を追加探索へ変えた等時間を分けて測りました。

研究の読み物は [READING.md](READING.md)、手法が正しく適用できる条件は [PROOF.md](PROOF.md)、実トレースは [INDEX_TRACE.md](INDEX_TRACE.md)、採否は [TRIALS.md](TRIALS.md)、仕様と順位の再現根拠は [OFFICIAL_EVIDENCE.md](OFFICIAL_EVIDENCE.md)。公開用の元ソースと完全なGNU C++23単体の研究ソースは `source/`。採点の正当性は全測定出力で公式Rustビジュアライザと独立Pythonリプレイが一致することで確認しました。計時中は1コア、入力ごとに腕の順序をずらし、公式採点はタイマー外です。

## 再現

公式ZIPのRustツールをリリースビルドして `gen` と `vis` があるディレクトリを指定。公式公開の本番種ファイルは開発入力との重複排除にだけ使います。以下はこのディレクトリからの例です。

```bash
(cd /path/to/official/tools && cargo build --release --bins)
OFF=/path/to/official/tools/target/release
SEEDS=/path/to/official/system-seeds.txt
bash reproduce.sh "$OFF" "$SEEDS" /tmp/ahc023-new kernel 3
bash reproduce.sh "$OFF" "$SEEDS" /tmp/ahc023-new trace 3
bash reproduce.sh "$OFF" "$SEEDS" /tmp/ahc023-new fixed 3
for p in dev1 dev2 dev3 dev4 aisle dev5; do
  bash reproduce.sh "$OFF" "$SEEDS" /tmp/ahc023-new "$p" 3
done
python3 short_table.py results
g++ -std=gnu++23 incumbent.cpp -o /tmp/ahc023-official-best
```

固定仕事は配分を回数で固定するため出力SHAを追試できます。時計型の研究ではCPUによる僅かな点差があり、凍結・採否に使った実測値は `results/` の行を参照してください。保留の再実行は `FREEZE.json` のソースSHAが一致する場合にのみ、同じ再現コマンドの最後のモードを `held` として使用できます。保留はすでに採否に使ったので、これ以降の設計・採否には使わないでください。

再利用できる小ヘッダと、何を後で直すべきかは [LIBRARY_PROPOSAL.md](LIBRARY_PROPOSAL.md) と [LIBRARY_FEEDBACK.md](LIBRARY_FEEDBACK.md)。最良版に取り込んだことを意味しません。次は [区画全体の作物型・在庫の共同配分](NEXT_EXPERIMENT.md)。
