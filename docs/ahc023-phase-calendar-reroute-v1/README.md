# AHC023：日別通路と作付けを初期から一緒に選ぶ

**過去の開発48件で改善。正式な順位はまだ変わっていない。** 同じ実行機・1,700msにそろえた旧版3つの各ケース最高点 **38,238,700** → **40,279,975**（**+5.338%**、48勝0敗）。公式のロック済みRust採点器と独立再生が全192出力で一致。候補の最長1.7253931秒。2群は種・入力バイトのハッシュとも重複0だが、いずれも過去に使用済み。正式最良1,614,347,600（52位相当）、本番1位1,782,120,500は別の比較。

| 過去の開発群 | 旧3版のケース別最大 | 新候補 | 差 | 最大改善を除外 |
|---|---:|---:|---:|---:|
| dev3・24 | 19,290,000 | 20,327,525 | +1,037,525 | +973,000 |
| dev2・24 | 18,948,700 | 19,952,450 | +1,003,750 | +945,750 |
| 合計 | 38,238,700 | 40,279,975 | +2,041,275 | +1,976,750 |

候補が比較版を上回った最小差は22,225点。凍結済み本番52位相当そのものを同じ環境で再実行した値は37,997,800。[集計](reroute-gate-summary.json) とCSVに水路難度別・入出力ハッシュ。ケース別最大は3版から計算した厳しい対照で、単独の提出スコアとは異なる。

## 発見

- 前月の収穫と当月の植付で使う道を同じ時相に置く。入口から各作業区画への経路を予約し、その区画を次に再訪するまでの窓だけに作物を植える。植付は到達木の奥から、収穫は入口側からで実行可能。
- 同じ収穫日を持つ実IDを全区画の窓に共同割当する。植付期限より先に植え、加点は期限から収穫日までの公式の日数のまま。短い期限から埋める単調マッチングで、固定通路暦に対する実在庫配分は厳密。
- 複数区画の作業時相をまとめてずらし、時相ごとの別通路も選べる。良い初期候補を従来と同じ実グラフ仕上げ360msへ渡す。単に同じ計算をして捨てる時間対照も[8件](hybrid-screen-dev3.csv)で比較。
- 反例：植えるたび将来の通路を固定する案は24件で−12.03%。在庫より固定した通路が上限を狭めた。最終の固定した窓で実IDだけ最適化する案も96出力計+950点にとどまった。

## 再現

- [問題・採点条件](https://atcoder.jp/contests/ahc023/tasks/asprocon10_a)。GNU C++23、[候補](candidate_reroute_v1.cpp) の単一ファイル、コード内最適化。引数なしが固定候補。実提出はしていない。
- [公式ツールZIP](https://img.atcoder.jp/ahc023/asprocon10_5XtyY7PgVPtBANvV.zip)からCargo.lockを保ち gen と vis をビルド。[ツール・コード版](TOOL_PINS.txt)・[依存のチェックサム](vendor_checksums.json)。最終48件・同時間8件は元の公式vis。前半の試作は別の公式採点コアと独立再生で照合。
- [凍結旧版](https://github.com/tokotoko7777/ahc-workspace/blob/61b047ac6046590198f5af71603d5f7da3e256b3/docs/ahc023-phase-witness-exchange/candidate.cpp)、[graph-lazy](https://github.com/tokotoko7777/ahc-workspace/blob/8e9bc40db101e1d5e65415618a1518ecf0feb063/docs/ahc023-phase-turnstile/src/graph-lazy.cpp)、[longtail](https://github.com/tokotoko7777/ahc-workspace/blob/8e9bc40db101e1d5e65415618a1518ecf0feb063/docs/ahc023-phase-turnstile/src/parent-longtail.cpp)。cohorts 配下に2群の種と入力SHA-256。最良以外も試作ソースを残した。

    python3 -B summarize_reroute_v1.py
    g++ -std=gnu++23 candidate_reroute_v1.cpp -o candidate
    taskset -c CPU python3 -B bench_focus_fair.py dev3 dev2 --cpu CPU --cases-root /path/to/cases --scorer /path/to/vis --lock /path/to/existing-lock --output comparison.csv --arm candidate=./candidate --arm full=./incumbent --arm graph-lazy=./graph-lazy --arm longtail=./longtail

cases-rootに、公式genで生成・ハッシュ照合した dev3、dev2 と各manifestを置く。時計停止のあるため、別ホストで同じ出力バイトを保証しない。未使用群と本番は未判定、mainは未変更。
