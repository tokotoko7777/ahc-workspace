# AHC022 本番3,000件の同条件監査

[公式問題](https://atcoder.jp/contests/ahc022/tasks/ahc022_a)・[公式質問](https://atcoder.jp/contests/ahc022/clarifications)。2023年8月終了済み、4秒／1,024MiB、10,000計測。公式絶対点は ceil(10^14×0.8^誤答数 / (配置費+計測費+10^5))。相対点はケースごとに round(10^9×自分の絶対点／最大絶対点)、3,000件を足す。

| 公式データ | SHA-256 |
|---|---|
| [本番seed](https://img.atcoder.jp/ahc022/seeds.txt) | 2154215b63e063812cf2bb0ee2370c5193ae4682a3f7ce260e82a52a07663206 |
| [ケースの入力メタデータ](https://img.atcoder.jp/ahc_standings/ahc022/input.csv) | 144726d1aed0310736ffcdc74be1ebddc0e712e45bba355d861bb728f6e095cd |
| [ケース別の絶対得点行列](https://img.atcoder.jp/ahc_standings/ahc022/result.csv) | 5864a1b7c0699e66db295ed12611c53567e944f5bbd8965621ac8648b34e2cf1 |
| [最終順位JSON](https://atcoder.jp/contests/ahc022/results/json) | 96ec991d8cbedda00a0f71024f6244081e8a61c1aba019de2304e96964d62192 |
| [公式ツールZIP](https://img.atcoder.jp/ahc022/u4u4grds7n.zip) | d4bc4f50335717fe862a2d822c500fdb5d09addd638c5b3518e247ee660ff58d |

公開表にあるのは順位だけでなく、1,063人の**絶対点**。ケース最大値と、正式相対点を整数で再構成し、最終首位Jirotechの **2,808,216,532,758** と照合。負などの不成立点は正の最大値に含めず0相対点。専用の監査スクリプトでは整数式と商・余りによる丸めを独立に照合。新候補によって最大が変われば順位参加者全員を同じ基準で採点し直す。「固定基準」と「候補も順位対象に加えた共通基準」は別列で残す。

公式genには公開seedを**パラメータ上書きなし**で渡す。上書きするとSが同値でも乱数の消費が変わり、入口やノイズ列が異なる。元の順の全3,000ファイルの連結SHAは a7de90d18b5cb76627acdb032a038d37d29713726a0017d01bae03b3f5f150a9。以前の[監査](https://github.com/tokotoko7777/ahc-workspace/blob/8e7f5ef9c7866da0db52954c549e62fa5fc5c791/problems/ahc022/OFFICIAL_AUDIT.md)と同じ入力連結SHA、メタデータも3,000全件一致した。公開表に盤面バイトの個別ハッシュはないので、公式生成の再現と区別する。

全腕で同じ入力と通し番号順のノイズ列を与えた。別の問い合わせ先を選んだ後、同じ番号のノイズは同じ位置を観測しているという意味ではない。公式Rustの5指標を、出力を独立に再生して計算するPythonの整数採点と比較。ストレスでは別プロセスとして手順自体を独立対話で照合。AtCoderに実提出はしていない。

## 実行手順

公式ZIPを展開して、そのツールディレクトリで cargo build --locked --release --bins。各公式ファイルは上表から新規ディレクトリへ seeds / inputs / scores / ranks の名前で保存する。Python 3.10+ と GNU C++23。Linuxでは実際に利用可能な別の論理CPUを指定（taskset -pc $$ で確認）。同じ入力の2腕は同一CPU上で実行順を交代。旧版は先に単独で測定したので、等条件の比較対象は同時に測った新対照を使う。

    bash reproduce.sh formal /path/to/extracted/tools ../ahc022-untouched ./official '0 1 2 3'
    bash reproduce.sh local /path/to/extracted/tools ../ahc022-untouched-local ./official 0

## 今回の正式監査

観測結果を見ずに凍結した単一ファイルの SHA-256 は `bfd5c5a4c7386cd37a17150256731d6062238760d2af3d29a96c7af1a897edd8`。公式生成で確認済みの同じ元入力3,000件と照合し、前回の検証済み保存版（旧 `dense`）の各入力SHA・絶対点を使用。新候補は全件を公式ツールと独立整数採点で採点し、当時の1,063人と共通のケース最大値・整数丸めで再集計した。新しい最大はなく、首位再現値は変わらない。[結果JSON](results/authentic/summary.json) とケース別20表。旧・新の比較が成立した本番の正確な勝/分/負は2,093 / 900 / 7。正式順位を出すための外部提出はしていない。
