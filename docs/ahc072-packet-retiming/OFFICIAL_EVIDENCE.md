# 本番2,000件の比較方法

[公式問題](https://atcoder.jp/contests/ahc072/tasks/ahc072_a) では T（命令数）+100000E（残った駒）を小さくする。各ケースの公式相対得点は round(10^9×全有効提出の最小絶対得点 / 自分の絶対得点)。2000件の各丸めを合計する。元の順位表の非正の無効値は最小基準から除外し、得点は0。

| 公式資料 | SHA-256 |
| --- | --- |
| [本番seed一覧](https://img.atcoder.jp/ahc072/seeds.txt) | `67cf8463e118af25951c5e583a5b41607e58143174ac6aa6ca8477285fa70323` |
| [公式ケースメタデータ](https://img.atcoder.jp/ahc_standings/ahc072/input.csv) | `ddba4faf734b71fe1b58bc35696fdeb51af863ff7bf0938406f972d63bc25770` |
| [公開採点行列](https://img.atcoder.jp/ahc_standings/ahc072/result.csv) | `a67a32d6e01197c53bee4b616c21c77f978c03005b1071ec03bf10bff1705a6d` |
| [公式ツールファイル](https://img.atcoder.jp/ahc072/BrsBAXF2.zip) | `f0a36b87eb9b6291efe91434c9916a66156106ed04e56a9e25350fa73c393912` |

[公式結果JSON](https://atcoder.jp/contests/ahc072/results/json) の1位は mech_39。公開採点行列は1,056参加者×2,000件。各ケースの最小値を取り上記を整数で丸め直し、当時の首位1,995,670,086,683を再現した。配布100件はこの計算には混ぜていない。

公式ジェネレータ `--verbose` の `file,seed,N,K,M,walls` を公式CSV全件と照合。同じ盤面テキストで各腕を解き、公式Rust採点と独立の順序付き塔の再生を行う。凍結候補が更新したケース別基準値があれば、過去全員を同じ基準値で再計算する。比較用の旧2腕も同時に加えた三腕共通基準は別に表示し、「候補だけを本番に追加した場合の順位」と混ぜない。AtCoderへの送信はしていない。

```sh
t=/path/to/tools/target/release
g++ -std=gnu++23 candidate.cpp -o candidate
g++ -std=gnu++23 -DMODE=0 -DPOST_MODE=0 candidate.cpp -o random320
g++ -std=gnu++23 -DAHC072_BATCH=1 legacy.cpp -o legacy_group
python3 formal.py /path/to/seeds.txt /path/to/input.csv /path/to/result.csv /path/to/results.json "$t/gen" "$t/vis" candidate random320 legacy_group candidate.cpp audit-work --freeze 7b6baf0c52021d958b314973a2bbcb162127a87ebfa9381a69c816a1cfed366a
```


順に連結した2,000入力のSHA-256は 1d0602114521dc45e107274127bcf6f6577963616475ba9be879913ab5d4bae8。出力別SHAと各採点基準を分割CSVに保存。3腕全6,000出力を公式採点と独立に検査した。集計は formal-summary.json。
