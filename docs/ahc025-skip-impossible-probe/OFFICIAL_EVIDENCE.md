# AHC025 公式本番5,000件での比較

[公式問題](https://atcoder.jp/contests/ahc025/tasks/ahc025_a)、[公式質問・係数訂正](https://atcoder.jp/contests/ahc025/clarifications?lang=ja)。絶対点は **1＋round(100×母標準偏差)** で小さいほど良い。順位点は各ケースで「自分より良い人数＋自分を除く同点人数の半分」を順位として、公式本番は公式告知のとおり係数10^8。失敗はそのケースの順位点0だが、提出者数の分母には残る。各ケースを整数で個別に丸める。

| 公式資料 | SHA-256 |
|---|---|
| [本番seed](https://img.atcoder.jp/ahc025/seeds.txt) | 8a39261299bef0387172c0e0c4523c49b0cb993efd4f702ec7cf5124cf5b4c55 |
| [ケース番号・seed・N,D,Q](https://img.atcoder.jp/ahc_standings/ahc025/input.csv) | f976c335d6768704d98d48ff174bab34fff41a4ab1b72d91d74fd142a07b91ad |
| [公式採点行列](https://img.atcoder.jp/ahc_standings/ahc025/result.csv) | 3656f77a7b2c5c59e1e1e78d39eeb5c47d89f830e24d708da2beba914ec1dbeb |
| [公式結果JSON](https://atcoder.jp/contests/ahc025/results/json) | eb86244b1287b95a65023919a5925cdda3845f0605fd30014651feb9be08c4af |
| [公式Rustツール](https://img.atcoder.jp/ahc025/tNvZmDfV.zip) | ac864127f401f74403a464f45d4188ba65e5caa680ab42e2f14bd6824710fdfe |

採点CSVの冒頭は rank_min,100000000、ここで rank_min は集計方式を指定するヘッダであり、行列の各セルは**順位番号ではなく絶対点**。実際、eijirouの先頭ケースは102,740で1,085人の順位ではあり得ず、公開行列の数値から全員を復元して首位 eijirou の **492,832,027,444** 点に完全一致した。答えコード・提出ソースを見ていない。[公式の最終順位ビューア](https://img.atcoder.jp/ahc_standings/index.html?contest=ahc025)を参照。

公式genへシードだけを渡して5,000件を入力順どおり再生成し、全件のN,D,Qとseedをメタデータに照合。生成入力のファイル順連結SHAは b62d14f9d307992485fc99877aec2444c08b4ebff4e05ecb510940fcd552037e。元入力ファイルの直接ハッシュ公表はないので、公式の通常生成経路の再現を根拠とする。後から採否の調整には使わない。

公開1,085人が対戦相手の固定参照でも、新規1人（自分）を加えた1,086人で過去の全員を再集計した結果でも比較。後者では自分を加えた順位表ごとに首位の得点も再計算。旧版と候補を同時に追加するのではなく、どちらも1,086人の同じ規則の仮想順位とする。AtCoderに再提出していないため、実際のプロフィール順位ではない。

公式Rustテスタの絶対点を独立整数式（isqrtと整数丸め）と対話出力の再生で照合。全プレイヤーの重さ自体は公式genで再現した対話テスタだけへ渡し、ソルバはN,D,Qと問い合わせへの符号だけを受け取る。

## この研究での参照

今回凍結する前の参照は高Q改善を検証済みの11位相当版（source SHA-256 `b61ec5445e092b28d16ff380d472e7372e04f9a89981e0d1b16f514ab1c7d7ea`）。同じ5,000件で483,411,188,080点、同じ仮想順位表での首位eijirouは492,735,451,368点。低中Qのうち3N≤Q<10NでD≤7のみを更新対象とし、それ以外の対話出力は一致を検査する。真正の全高Q2,072件の対話ハッシュは前回凍結版のアーカイブとも照合する。実際のAtCoder提出はしない。

公式ZIPを構築する: `cargo build --release --locked --bin gen --bin tester`。上表の公開資料を別ディレクトリに seeds / inputs / scores / ranks で保存しハッシュ確認。同じスケールの点だけ比較する。公開当時の首位点と一人追加して再集計した後の首位点は異なる。
