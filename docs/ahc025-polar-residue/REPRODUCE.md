# 記録の追試

作業場所はこのフォルダ。GNU C++23、Python 3.12、Linux。実測環境はg++ 14.2、CPU8、共通の排他ロックを使用。独立試験前に一度実行環境へ再接続している。凍結済み48項目を再照合してから未使用の全ての入力を新規生成した。CPUアフィニティーは前後とも0–8、再接続後のモデル名はAMD EPYC 9V74。接続前後に同じ物理ホストかどうかは不明。接続前の開発と接続後の未使用は別の表で、未使用の全腕は再接続後に交替実行した。

## 公式のツールなしで検算する

    python3 -B check_published.py

FILES.sha256を検算した後、長いCSVの分割を元に戻して凍結時のSHAを照合。開発・未使用の同一入力対、勝敗、合計、保護領域の対話、公開した各順位点の計算を確認する。生の対話や順位表の取り直しではない。

## 提出形の単一ファイル

    g++ -std=gnu++23 solver.cpp -o solver
    bash verify.sh scratch-build

上は最終ソルバだけ、下は4本とユニットテスト、サンプル。ソース冒頭にGCCのO3指定があり、fast-mathや追加のCPU命令の指定はしない。対照のdirect.cppは中点法の診断用であり、コンパイル時に -DD2_DIRECT_MID=0 が元の方式、1が中央始動、2がモデル始動。実際の単一提出候補にはその指定は不要。

[公式問題](https://atcoder.jp/contests/ahc025/tasks/ahc025_a) / [係数訂正](https://atcoder.jp/contests/ahc025/clarifications?lang=ja) / [公式Rustツール](https://img.atcoder.jp/ahc025/tNvZmDfV.zip)。tools/Cargo.toml が見えるように展開し、次のように実行。絶対点は公式Rustと、[整数の平方根を使う独立実装](run.py)を照合。ソルバに渡すのはN,D,Qと符号だけで、真の重みを含むファイルはテスタに渡す。

    (cd tools && cargo build --release --locked --bin gen --bin tester)
    mkdir -p scratch-one
    printf '7250035553101485688\n' > scratch-one/seeds
    tools/target/release/gen scratch-one/seeds --dir scratch-one --D 2
    tools/target/release/tester ./solver < scratch-one/0000.txt > scratch-one/dialogue.txt

## 同一の入力で4本を再実行する

    export AHC_LOCK=/tmp/ahc-matched-benchmark.lock
    python3 replay.py A scratch-A --cpu 8
    python3 replay.py hold-eligible scratch-confirmation --cpu 8

出力先は空の新規フォルダ、CPU8は利用できる1論理コアに置き換える。引数はA、B、hold-natural、hold-eligible、stress、guard。公式genの通常生成、端点と保護だけはN,D,Qを指定する。生成後に全入力のSHAが記録と異なれば停止。同じ入力で4版を交替実行し、結果と対話を保存する。すでに見たseedを新しい採否用には使わない。初期開発は多くの設定を動的に切り替えており、この追試はその全設定ではなく、凍結した4本の再実行。

## 本番の数値の再計算

本番を測定した場合、[公式採点行列](https://img.atcoder.jp/ahc_standings/ahc025/result.csv)を scores として置き、[公式結果](https://atcoder.jp/contests/ahc025/results/json)を ranks とする。他の参加者のソースは使わない。

    python3 second_rank.py scores formal/ranked --out rank-again.json
    cmp formal/independent.json rank-again.json
    python3 manual/rank_exceptions.py .
    python3 manual/matched_field.py scores
    python3 manual/split_audit.py --ledger-only

本番の各ケースに旧1,085人とは別に1人だけ加え、1,086人でケースごとの順位点を再集計。新旧同時に加えない。[公式seed](https://img.atcoder.jp/ahc025/seeds.txt)と[ファイル番号・N,D,Q](https://img.atcoder.jp/ahc_standings/ahc025/input.csv)から再生成した。全入力連結SHAは b62d14f9d307992485fc99877aec2444c08b4ebff4e05ecb510940fcd552037e、元の入力の直接ハッシュは未公表。詳細は[前回の2位相当の出典と条件](../ahc025-high-dyadic/manual/OFFICIAL_EVIDENCE.md)。formal.py は元の凍結ディレクトリでのみ実行できる測定スクリプトで、バイナリと公式行列を含まないこの配布物をそのまま実行するものではない。

## 開発記録

source/ は当時の試行コード。個別の作業ディレクトリを前提とした生成スクリプトも保存している。実装の検証箇所は library/polar_joint.hpp と tests/optjoint.cpp、tests/polar_joint.cpp。元のCSVが150KBを超えた場合はヘッダを付けて360行ごとに分割した。exclusions.??.txt はファイル名順に連結すると元のリストとなる。時刻停止のある旧版では他のマシンでも出力が完全に同じとは限らない。
