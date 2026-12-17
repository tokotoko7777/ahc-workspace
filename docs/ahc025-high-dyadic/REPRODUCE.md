# 追試の手順

GNU C++23、Linux、Python 3.12以上。測定環境はg++ 14.2。ソースの先頭にGCCのO3指定を含め、追加の -O3、CPU命令、fast-math は要求しない。条件が再現できない機種では時刻で止まる探索やビルド済みバイナリのSHAが変わり得る。

## 配布された台帳を手元で検算する

配布物を変更する前に同じディレクトリで実行する。

    python3 check_published.py
    bash rebuild.sh scratch-source
    bash verify.sh

最初のコマンドは公式ツール不要。分割CSVを組み直してSHA-256、開発と保留の非重複、点数・勝敗、各ゲートでの比較を検算する。実際の独立再実行とは異なる。rebuild.shは新しい作業ディレクトリに旧ソルバをコピーし、試行コードを順に生成、最後に単一提出候補・計算量対照が配布物とバイト一致するかを調べる。verify.shはライブラリと数式検算、サンプルをテストし、3本のC++を1ファイルずつビルドする。

## 単一ソースを公式テスタで実行する

[公式の出典](manual/OFFICIAL_EVIDENCE.md)からZIPを取得し、tools/Cargo.toml が見えるように展開する。以下は新規seedの例。重みを含むテスト入力を解答に直接与えず、必ず対話テスタに渡す。

    (cd tools && cargo build --release --locked --bin gen --bin tester)
    mkdir -p scratch-one build
    g++ -std=gnu++23 solver.cpp -o build/solver
    printf '7123986512359700313\n' > scratch-one/seeds
    tools/target/release/gen scratch-one/seeds --dir scratch-one
    tools/target/release/tester build/solver <scratch-one/0000.txt >scratch-one/dialogue.txt

## 固定された腕の比較を再生する

配布物に同梱した再生用プログラムは、各開発パネルの記録済みseedから同じ入力を公式genで再生し、各入力のSHAを照合する。端点だけ公式genのN,D,Q固定オプションを併用。旧版、旧増量、候補を同じ入力に当てて順番を交替させる。新しい保留として再利用しない。

    export AHC_LOCK=/tmp/ahc-matched-benchmark.lock
    bash verify.sh
    python3 replay.py A replay-A --cpu 8
    python3 replay.py B replay-B --cpu 8

実行済みの記録があれば同じ方法で hold-natural、hold-eligible、stress、guard をAの代わりに指定する。再現先は空のフォルダにする。CPU番号は使用できる1論理CPUに置換し、他の測定と同じ排他ロックを指定する。

除外リストは配布時のみ分割している。実験ディレクトリに戻すには cat exclusions.??.txt >exclusions.txt とする。

## 本番と同じ順位を復元する場合

今回のソルバを凍結状態・同一の機種で逐一再実行するスクリプトは formal-run.sh、formal.py。凍結時のバイナリ、ホールドの全ハッシュ、公式入力と以前の台帳の照合を要求し、条件が一致しなければ進まない。移植先で単に正式の集計を確認したいときは、ソルバを走らせず公式公開の全絶対点行列と各入力での得点を照合する。順位算出を実施した場合は次の手順。公開の結果CSVのファイル名を scores とする。

    python3 second_rank.py scores formal/ranked --out rank-replayed.json
    cmp formal/independent.json rank-replayed.json

これで元1,085人を新旧の各版に対して追加順位まで再計算する。これは順位行列の独立計算であって、ソルバの再提出や実際の公式順位の変更ではない。
