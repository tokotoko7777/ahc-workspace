# 追試手順

このフォルダ内で実行する。Linux、GNU C++23（実測はg++ 14.2.0）、Python 3.12を使用。時刻による終了条件があるので、別の機種では完全な同一出力を保証しない。

## 台帳を確認する

    python3 -B check_published.py

公開ファイルのSHA-256、分割した台帳を結合した後の凍結時のSHA-256、同一入力の開発・独立試験、合計、勝敗、保護範囲を確認する。5,000件の順位点台帳も同梱している場合は点数と首位点の集計も照合する。これは生の対話の再実行ではない。

## 単一ファイルを動かす

    g++ -std=gnu++23 solver.cpp -o solver
    bash verify.sh scratch-build

1行目は試験候補だけ、2行目は対照を含む5本と3種の単体検証、使用例。冒頭のGCC pragmaでO3を指定。fast-mathやCPU命令セット指定は不要。検算プログラムではassertを無効にしない。

[公式問題](https://atcoder.jp/contests/ahc025/tasks/ahc025_a) / [質問回答と係数訂正](https://atcoder.jp/contests/ahc025/clarifications?lang=ja) / [公式ツール](https://img.atcoder.jp/ahc025/tNvZmDfV.zip)。公式ツールは tools/Cargo.toml が見えるように展開する。真の重みを含む入力はテスタだけが受け取る。次は開発Aの先頭1件。

    (cd tools && cargo build --release --locked --bin gen --bin tester)
    mkdir -p scratch-one
    printf '8001378316994776450\n' > scratch-one/seeds
    tools/target/release/gen scratch-one/seeds --dir scratch-one
    tools/target/release/tester ./solver < scratch-one/0000.txt > scratch-one/dialogue.txt

## パネル単位で対照も実行する

    export AHC_LOCK=/tmp/ahc-matched-benchmark.lock
    python3 replay.py A scratch-A --cpu 8
    python3 replay.py hold-eligible scratch-confirm --cpu 8

CPU8は使える1論理コア、出力先は未作成の場所へ置き換える。タグは A、B、hold-natural、hold-eligible、stress、guard。最初の4種類は公式gen通常生成。最後の2種類のみ形状 N,D,Q を指定。全入力のSHAが一致した後で、1入力ごとに5本の順番をずらして測定する。端点と保護以外では、含めるかどうかも解答結果から選んでいない。開発初期に調べた派生案すべてをこのコマンドで繰り返すものではない。

[run.py](run.py) が公式Rustと整数の平方根を使う独立採点を照合する。分散の丸めは、袋の合計 Sᵢ、袋数 D として M = 10,000 × (D ΣSᵢ² − (ΣSᵢ)²)、k = floor(√M / D)、絶対点 = 1 + k + [4M ≥ D²(2k+1)²]。左右の向きや要素順が異なるだけの質問は重複と数え、回答の符号・質問の重なりや範囲・全Q個・出力も検査する。

## 開発版を読む

source/ は各実験時のC++単体と、当時の別々の作業先を前提にした生成スクリプトの記録。以下の実行時引数が選択するのは開発用の手法で、正式候補にはこの切替はない。

- study.cpp（1–6）: 節約分を未使用、従来の延長、未確定バケツを細分、従来の再始動、今回の直接判定、初めから片側の符号が分かるものに限定。
- gaps.cpp（7–9）: 隣り合う重みの差を1個ずつ補正、3個、16観測ごとの最大6個。
- mixed.cpp（10–13）: 3個補正＋直接判定、延長＋幅48、旧の修正枠も1/5移管、最後の案＋3個補正。

例：g++ -std=gnu++23 -DPIVOT_LOG source/study.cpp -o study でビルドし、tools/target/release/tester ./study 5 を同様に使う。dev-ledger/ が開発用、results/joined-A.csv・joined-B.csv が静的版の再測定。ファイルが150KBを超えたCSVはヘッダ付きで360行ごとに分割。exclusions.??.txt は辞書順に連結。ダミー質問も全Q個に含む。

## 本番の集計の検算（全5,000件の台帳がある場合のみ）

[採点結果行列](https://img.atcoder.jp/ahc_standings/ahc025/result.csv) を scores、[公式結果](https://atcoder.jp/contests/ahc025/results/json) を ranks という名前で置く。他の参加者の解答・コードは使わない。

    python3 second_rank.py scores formal/ranked --out rank-again.json
    cmp formal/independent.json rank-again.json
    python3 manual/rank_exceptions.py .
    python3 manual/matched_field.py scores

[公式seed](https://img.atcoder.jp/ahc025/seeds.txt)・[番号と形状](https://img.atcoder.jp/ahc_standings/ahc025/input.csv)とgenによる入力の検証手続きは [前の資料](../ahc025-high-dyadic/manual/OFFICIAL_EVIDENCE.md) も参照。formal.py は元の凍結ディレクトリ・ビルド済みバイナリ・旧台帳を使う測定時の記録で、このテキスト資料だけで動作する再生コマンドではない。

## 対話監査

    python3 -B manual/order_audit.py --ledger-only

公開済みの比較回数台帳から、単品整列が安い場合・同じ場合・高い場合の実測合計を再計算。元の記録から作った台帳で、元の対話そのものを公開しているわけではない。k は元の整列の単品比較数、r は今回の比較数。kept は元の整列後の質問から末尾の連続した「0対1」を除いた部分まで再現できたかを表す。この末尾には通常の問い合わせも含み得るので、kept は補助診断に過ぎない。

保存した生の対話がある実行環境では、manual/order_audit.py --held は独立試験、--official と過去の版の対話保存先を渡すと本番の単品比較列を監査する。C++の整列関数を呼び出すのでなく、新方式の比較する順をPythonで再現し、隣接する要素が実際に比較済みであることを調べる。旧版については、残り予算に収まる最も大きな未処理のグループを復元し、記録されたピボットがその中に実在すること、全比較が新しい順位と同じ答えを持つことを照合する。

追加の manual/move_replay.py は開発用生ログのある環境で、実際の大小の返答列を診断用バイナリへ与える。全ての質問と最終回答が一致した場合だけ、交換ログに対し、真の二乗和が厳密に減少しているかを採点側で計算する。事後の検算であり、新たな候補の採否にも正式順位にも使用しない。
