# AHC023: 一次候補を一枚に絞らず、正味の二次拡張を比べる
研究前の本番同条件の最高は **1,614,347,600点・52位相当**、本番首位 sugim48 **1,782,120,500点**。今スライスの採否・厳密な本番比較の有無は FORMAL_STATUS.txt。元の採点出典は OFFICIAL_EVIDENCE.md。公式問題・公式ツール・公式数値・自己Gitだけを使いました。

一次の最高点そのものと、盤面の道・時間に余裕を残すメリットは違います。一次点が同点または僅差の別の閉塞マスクを最大3件だけ保持し、二次で実際にどれだけ空きを埋められるかを同じ候補から比べました。もっと多く試すメリットと、別マスクにしたメリットを混ぜないため、最善マスクだけを同じ回数で別の順で再詰めした対照も用意しています。再詰め前の修復日だけ速く分かる腕、衝突する候補を複数レーンで同時割当する腕、先に小さい二次作物を配置してから一次を求める腕は別です。

何が有望で、どこで期待が外れたかは STUDY.md、汎用部品は LIBRARY_PROPOSAL.md。実験の事前条件は PROTOCOL.md、出典は PROVENANCE.md。まず父となった本番最良を使うなら parents/incumbent.cpp、今回の凍結候補は存在する場合だけ frozen_candidate.cpp（未採用なら正式最良として扱わない）。比較対象と検討版を source/ と results/ に保管しています。

## 再現
公式Rustツールをreleaseでビルドし、genとvisを含むディレクトリ、および公式の本番種ファイルを指定します。本番種は、開発・保留への混入を除くためにだけ読みます。

```bash
OFF=/path/to/official/target/release
SEEDS=/path/to/official/system-seeds.txt
bash reproduce.sh "$OFF" "$SEEDS" /tmp/ahc023-secondary kernel 3
for a in fixed-shadow fixed-arms cert-fixed joint-fixed bound-fixed dev1 dev2 dev3 dev4 dev5 seed-order; do
  bash reproduce.sh "$OFF" "$SEEDS" /tmp/ahc023-secondary "$a" 3
done
python3 short_table.py results
g++ -std=gnu++23 parents/incumbent.cpp -o /tmp/ahc023
```

タイマー型はCPUによって細かく点が変わるため、当時のケース別測定は results/ を参照。固定仕事で同一を主張する場合は出力SHAで照合。凍結済み保留を追試するなら同じCLIで held を選べます。この保留は、以後の設計、閾値の設定、別候補の採否には使わないでください。reproduce_formal.shは事前ゲートが通っていて公式原本を照合できる場合に限り真正本番を再現します。Gitへの書込み・外部提出はこの作業では行っていません。

任意の固定足形診断（選定外。上記の dev1 再現出力を入力にします）：
```bash
python3 -B fixed_footprint_stock.py --check --vis "$OFF/vis" \
  --inputs /tmp/ahc023-secondary/dev1/in \
  --plans /tmp/ahc023-secondary/results/dev1-outputs \
  --scores /tmp/ahc023-secondary/results/dev1.csv --output /tmp/fixed-footprint.csv
```

### 小さな見方
入口から「分岐セル → 奥のセル」と「手前の行き止まり」に進めるとします。点が同じ作物を月1〜4に置くなら、分岐セルに置くと月2の奥の植付を妨げ、行き止まりに置くと奥にも月2〜3の作物を置けます。一次点は同じでも最終点は違います。一方、現実の高速探索では、この違いを調べている間に全く別の区画を試す方が得なこともあります。今回の検証ではこの二つを別々に測りました（実ケースの例ではなく模式例）。
