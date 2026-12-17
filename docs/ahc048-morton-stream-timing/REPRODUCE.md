# 人工テープによる再現

過去問のソルバや正式データは使いません。先に公開証跡を検証するだけなら、C++や共有ロックは不要です。

    python3 -B tools/verify_public_evidence.py

## 固定の人工テープ・別TU

LinuxまたはWSL、Python 3、GNU C++23（比較はg++ 14.2、`-O3` はC++内のpragma）、`taskset`、`flock`、GNU `timeout`。以下は別の独立な計時をするときだけ行います。作業先はこのフォルダと別にしてください。

    W=$(mktemp -d)
    python3 -B tools/generate_tapes.py "$W/tapes"
    python3 -B tools/verify_tapes.py "$W/tapes"
    cmp evidence/tape-manifest.json "$W/tapes/manifest.json"
    g++ -std=gnu++23 -Wall -Wextra -Werror source/feed_perf_fresh.cpp -o "$W/feed_perf"

入力は生成器が常に再生する固定の人工テープです。うちq16の6本だけを使います。点・配合順位・純色warm・照会列のSHAはmanifestにあります。入力の変更、stressの省略、別点の追加はこの比較に含めません。

## 収集コマンド

3つの窓を分けます。並走実験があるときは全員で同じロックファイルを使い、重い計算を止め、利用可能な1論理CPUを選びます。以下のCPU6は記録と同じ論理番号の例です。既存の共用ロックがあれば例の新規ファイルではなくそれを指定してください。

    CPU=6
    LOCK="$W/benchmark.lock"
    touch "$LOCK"
    bash tools/collect_fixed.sh exact "$W" "$CPU" "$LOCK"
    bash tools/collect_fixed.sh build "$W" "$CPU" "$LOCK"
    bash tools/collect_fixed.sh query "$W" "$CPU" "$LOCK"

- exactは全6本で公開の正解digestと比較します。buildはexactが成功した同じ実行ファイルのみ、queryはその後に同じbinaryでbuild96を完走した場合のみ。各窓が生成した`stdout`・`stderr`・`exit`、コマンド表、取得/解放スタンプを各ディレクトリに保存します。
- build窓180秒＋強制終了猶予4秒、query窓270秒＋4秒、子ごと45秒＋2秒です。exactは独立窓120秒＋4秒。最初の予定にあったquery 120/124秒は実行前に余裕を改訂し、比較対象・反復・子の上限は変更していません。実行後の延長や抜けの再試験はなし。不成立の窓は未判定のまま残します。この外枠は正式TLではありません。
- 実行せず順序・反復を見るには `python3 -B tools/collection_commands.py build` または `query`。4腕はブロックごとに M F S V、V S F M、F M V S、S V M F。検索方向はforward、reverse、reverse、forward。反転ブロックはテープの順も反転します。
- build stdoutは「反復・時間ns・CPU ns・破棄時間ns・破棄CPU ns」、検索stdoutは「周回数・実測問合せ数・時間ns・CPU ns」。集計はbuild/drop各16の中央値、queryは時間を実測件数で割り1,000倍して正規化。それぞれ各腕の4ブロック中央値を取ります。同テープ同blockの新/旧比にも4ブロック中央値を取り、通常3・stress3を別に扱います。公開の集計はキー単位で独立再計算できます。

公開tarはこの報告のC++ stdout/stderrをそのまま保持します。公開journalは相対コマンドと相対時刻に変えており、内部の絶対パス・環境識別子は収録していません。この再現にコンテストへの提出・Gitの変更・旧窓への追記は不要です。
