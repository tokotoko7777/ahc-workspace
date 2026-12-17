# 再現

公式Zipの置き場所とコンパイラ以外の外部依存は標準ライブラリだけ。Linux、GNU C++23（測定はg++14.2）、Python 3.12以上。全ビルドはソース内O3、追加-O等なし。CPU番号8は同じ1論理コアを指定できる番号に置換。共有ロックは全問題に同じパスを使用すること。

## Gitに保存した表の検算（公式ツール不要）

保存物を変更する前に、同じディレクトリで実行する。

    python3 check_published.py

ファイルのSHA、分割したCSVを連結し直したハッシュ、開発と保留の重複なし、各腕の点数・勝敗・最大改善除外、保護対象、採否条件、本番5,000件の比較台帳とケースごとの順位点を再照合する。これは保存された点数の集計検算。公式テスタそのものの再実行や、他の参加者1,085人の再集計ではない。後者は下記の手順を使う。

## 新規1ケースで解答とテストを確認する

このディレクトリで、公式問題ページのローカル版ツールを展開し、tools/Cargo.tomlが見える状態にする。公式ZIPのSHAは manual/OFFICIAL_EVIDENCE.md を参照。

    (cd tools && cargo build --release --locked --bin gen --bin tester)
    bash verify.sh
    mkdir -p scratch
    printf '59134729087654321\n' >scratch/seeds.txt
    tools/target/release/gen scratch/seeds.txt --dir scratch
    tools/target/release/tester build/solver <scratch/0000.txt >scratch/dialogue.txt

solver.cppはライブラリ展開済み。対話型なので重みを含むジェネレータ入力を直接ソルバに渡さない。候補の提出やAtCoderへの通信はしない。

## 実験の再生成

過去の記録が混在しない新しい作業ディレクトリを使う。ソースとmanual・library・examples・tests以外の記録専用ディレクトリは空のままにする。以前の検証と本番を含む除外集合はexclusions.txt、旧正式採点台帳はold-ledger.jsonでGitの内容ハッシュを固定している。ローカル環境で旧の実装・入力・公式ツールのSHAを確認する。

    bash replay-dev.sh 8
    export AHC_LOCK=/tmp/ahc-matched-benchmark.lock
    bash hold-run.sh 8

開発ゲート不通過ならfreeze.pyは停止する。通過時に作られるFREEZE.jsonにはソース、コンパイルしたバイナリ、開発表、使用したツールのSHAを記録する。採否試験の全スコアは同じ試験の入力・対話出力で独立に再計算する。各ケースの元の開発記録はevidence/、新しく生成した検証記録はresults/に置く。bench上の時刻・コンパイラ環境には差があり得る。

## 正式比較（採否ゲート通過が必要）

公式資料一式をarchive/に、旧コミットの docs/ahc025-contained-witness-filter/validation/original をprior/に置く。archiveのファイル名は seeds, inputs, scores, ranks, tools.zip（順に公式本番seed、入力メタCSV、絶対点行列、結果JSON、ツールZIP）。[出典とハッシュ](manual/OFFICIAL_EVIDENCE.md)を参照。候補を全件、旧版を事前指定100件（差が出れば旧版も全件）で再生。時間内・合法である全件のみ採点。本番順位は本人の提出ではなく、元1,085人にソルバ1人を加えて全員を再計算したときの順位。

    bash formal-run.sh archive prior 8
    python3 pair_summary.py

欠損時や時間超過は例外として停止する。順位計算は整数式と独立のDecimal丸め・二分探索で照合する。固定済み本番の成績を次の係数調整に用いない。
