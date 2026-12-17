# AHC056：自然24の入力のみを凍結

[事前登録](../ahc056-two-window-coverage-predeclared/README.md) と [合成で検証済みの実行器](../ahc056-two-window-coverage-runner/README.md) はそのまま。候補や点数を見ず、既使用IDだけを除いたストリーム先頭24を [AtCoder公式ツール](https://img.atcoder.jp/ahc056/zUbWUSnS.zip) の固定genで1回生成した。条件付きのケース選抜、追い生成、再抽選はしていない。

- 全24のseed、ストリーム位置、ファイル番号、N・K・T・X、入力SHA-256: [INPUT_MANIFEST.csv](INPUT_MANIFEST.csv)。公式genの生CSVは [generated.csv](generated.csv)、seed列は [seeds.txt](seeds.txt)、変更していない入力は [inputs/](inputs/)。
- 過去の除外台帳146源・3,490一意ID（真正2,000のIDのみを含む）と旧プレビューは完全一致。ストリーム位置0〜23、旧IDと重複0、種同士の重複0、入力SHAの重複0。N・K・T・Xはファイルからの独立検算と全24一致。
- 公式ZIP、genバイナリ、元の規約5ファイルと実行器33ファイル、正式40位相当の原本SHAは発行前後に照合。genのSHAは過去の正式再現記録と一致、ZIP内のRustソースとCargo定義5ファイルも展開物とバイト一致。[FREEZE_READBACK.json](FREEZE_READBACK.json) に版と全主要SHA、[LOCK_READBACK.json](LOCK_READBACK.json) に共有排他の事実を保存した。時間は排他引継ぎの証跡で、性能計測ではない。
- **原本や候補のソルバは未実行、採点・計時比較・本番入力・Git操作なし。** 公式ツールの配布例・真正入力の本文には触れず、真正は除外用seed IDだけ。表のN/K/T/Xは入力の仕様情報で結果や得点ではない。

ここから先は別承認で、既存入力とSHAを読み込む専用入口から旧stdoutを各1回だけ捕捉する。既存の runner.py execute と同梱 freeze_and_generate_only.py はgenを含むので、再現確認のためにも起動しない。後者は実行証跡としてコピーしたもの。読戻しは次だけでできる。

    sha256sum -c SHA256SUMS
