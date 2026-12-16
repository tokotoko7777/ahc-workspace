# 元の公式3,000件：相対得点の再構成

[公式問題](https://atcoder.jp/contests/ahc030/tasks/ahc030_a)、[公式質問](https://atcoder.jp/contests/ahc030/clarifications)。全油田の正のセルの集合が分かれば、成功絶対点は round(10^6×max(支払費用,1/N))。未成功の絶対点は10^9、無効な過去提出のケースは相対0。相対はケースそれぞれで round(10^9×有効参加者の最小絶対点／自分の絶対点)、合算して大きい方が良い。3秒、1,024MiB、操作2N²まで。

| 公式データ | SHA-256 |
|---|---|
| [本番seed](https://img.atcoder.jp/ahc030/seeds.txt) | 45933552af3c557ff53d4e1397ef9fe10cedea89f10fe8140ceb489569dacea2 |
| [ケースメタデータ](https://img.atcoder.jp/ahc_standings/ahc030/input.csv) | 57f4e664d458d14dc1feab9f24f5fc43e522eab3dab763066f5d47b8be075752 |
| [公式ケース別絶対点行列](https://img.atcoder.jp/ahc_standings/ahc030/result.csv) | 2ba001dcd7955e7f3607e9eb5e53737dbfa5d61e3e35d34c984ed9e4ba01f252 |
| [公式結果](https://atcoder.jp/contests/ahc030/results/json) | a85d5353c64a1b930d424129e74b0d577e3962a11ffbdeda57a5d4eea8ff7b38 |
| [公式v3ツール](https://img.atcoder.jp/ahc030/awGA15Om_v3.zip) | a4fb47c576734b848977db04cd61ce3192b57b15ff3e5fbea116a5fc64be7f7c |

行列は順位だけでなく1,132人の各ケース絶対点を含む。公式当時の最小値で再集計すると、首位terry_u16の2,140,937,483,257点を再現。候補がケース最小を改善した3件を基準値に含め、過去全1,132人の順位点も同じ分母で再計算した。旧候補の点も同じ分母を用い、当時固定分母の点は別欄に残す。各丸めを整数式と商・余りで照合した。実際のAtCoderへの送信はしていない。

公式genに本番seedのみを無指定で渡し、3,000行の順序・N,M,ε・油田の面積和を照合。全ファイル順連結SHAは f834e7ca41ecd1b0b2a1c8a2731361bf261c51f69605d9f58832a1edbc391351 で旧監査と一致。未公開ファイルとの直接比較ではなく、公式genを使用した再現。公式Rustと独立再生を照合した。別の配布入力・新規seedは元本番の順位比較に混ぜていない。

ツールを展開し、ツールルートで cargo build --release --locked --bin gen --bin tester。上表の公式ファイルを seeds / inputs / scores / ranks の名前で保存。

    bash reproduce.sh formal /path/to/tools ../fresh-full ./official ./prior '0 1 2 3'
    bash reproduce.sh held /path/to/tools ../fresh-local ./official

利用可能な別論理CPU番号を選ぶ。同じケースの比較2腕は同じCPUで順番を入れ替えた。

今回の基準は [前回の終端ポートフォリオ](https://github.com/tokotoko7777/ahc-workspace/tree/research/ahc-playbook/docs/ahc030-finite-joint-posterior)。同じ本番3,000件で686,012,826,122点（40位相当）、共通基準の首位2,140,787,627,196点。main [9fb8153](https://github.com/tokotoko7777/ahc-workspace/commit/9fb81532ac1f2092309b1e2887756e6c590c9c4d)、関連枝field-propagation・soft-surveys・official-auditとPR検索（該当なし）を確認。他者の解法・コード・提出・動画は閲覧していない。
