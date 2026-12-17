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

順に連結した2,000入力のSHA-256は `1d0602114521dc45e107274127bcf6f6577963616475ba9be879913ab5d4bae8`。前回は3腕全6,000出力を公式採点と独立に検査し、検証のケース列を `prior-audit/` に残した。[前回の監査手順](https://github.com/tokotoko7777/ahc-workspace/blob/8eb78ed3c16de37ded751da3cf9258ea5f0d1ec5/docs/ahc072-packet-retiming/OFFICIAL_EVIDENCE.md)も参照できる。


## 今回

前回の混色窓版の各ケース（元686,563手）を比較基準とし、凍結後に同じ本番2,000入力を現行1.45秒候補・旧版1.45秒対照で改めて公式・独立採点。全4,000出力が合法・残り0。同時間対照684,505手、候補622,464手。どの腕も過去のケース別最小を更新せず、過去の全1,056人をその共通基準で照合した。候補1,256,463,699,857、首位1,995,670,086,683。新たに提出した順位ではない。

公式ツールのZIPを展開後、ツールのルートで cargo build --release --locked --bin gen --bin vis。上表の資料を ./official 以下に seeds / inputs / scores、結果JSONを ranks の名前で保存。JSONのSHA-256は 68c0e375de5410f6a8e71b826c0007fa12da06eed85f8f58e3a7f77d1459f113。reproduce.shの --formal はジェネレータの --verbose 出力を公式メタデータと照合し、前回のケース表から全入力のSHAを確認する。同じケースの二腕は同じ論理CPUに固定し、走行順はケースごとに回す。
