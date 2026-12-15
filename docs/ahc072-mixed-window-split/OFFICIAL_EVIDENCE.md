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

## 今回の再訪の手順

今回は前回の凍結済み2,000行（`prior-audit/`）も読み、同じ元入力を再生成して、凍結した760ms候補と同時間の新規同色対照を元本番で解き直す。

```bash
mkdir -p official
curl --fail --location https://img.atcoder.jp/ahc072/seeds.txt -o official/seeds
curl --fail --location https://img.atcoder.jp/ahc_standings/ahc072/input.csv -o official/inputs
curl --fail --location https://img.atcoder.jp/ahc_standings/ahc072/result.csv -o official/scores
curl --fail --location https://atcoder.jp/contests/ahc072/results/json -o official/ranks
bash reproduce.sh /path/to/official/target/release ./formal-work --formal ./official '0 1 2 3'
```

`ranks` のSHA-256は `68c0e375de5410f6a8e71b826c0007fa12da06eed85f8f58e3a7f77d1459f113`。ツールは上表のZIPを展開後に `cargo build --release --bins` でコンパイル。CPU集合は `taskset -pc $$` で確認して、使える別々の論理CPUに変更する。同一ケースの二腕は同じ一つのCPUで順番を回して計測し、公式と独立採点まで照合。公式SHA、公式の入力メタデータ、盤面単位の前回SHA、まとめた全入力SHAをそれぞれ検証する。作業ディレクトリは前回の結果を上書きしない新規ディレクトリを使う。
