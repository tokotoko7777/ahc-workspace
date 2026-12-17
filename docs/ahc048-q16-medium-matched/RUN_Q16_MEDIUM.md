# 実行手順とガード（親のGoまで起動しない）

`python3 -B run_q16_medium_gate.py unit` は人工の層付け・固定stream・最大悪化/上端帯の門だけを評価し、公式gen・ソルバ・既知入力を触らない。検証済み正式12ピンは `PRE_REG_Q16_MEDIUM.md` とランナー内部に固定済み。動かす前に `SHA256SUMS` のコード・事前規約を照合。

`$FORMAL` は保護A、公式gen/vis、既存浮動2種独立再生の元stage、`$PORT` は凍結B/Dと3本の固定QA、`$EXCLUSIONS` は親が読み戻した最新除外、`$EXCL_SHA` はその `inventory.json` のSHA、`$OUT` はまだ存在しない今回のrun木。すべて相対ではなく作業時には解決可能なパスで渡す。CPU番号は共有枠として指定し、ロックファイルはいつもの共通パス。次の2コマンドは**別々の親指示に基づく**。第一段の `manifest` を保存・全33の署名/層/全発行seed・二重SHAを確認してから、第二段に署名を渡す。第一段だけでは採点なし。

    P=run_q16_medium_gate.py
    REG=PRE_REG_Q16_MEDIUM.md
    flock -x "$COMMON_LOCK" timeout -k 2s 83s taskset -c "$CORE" \
      env AHC048_MEDIUM_MATCH_LOCK=held python3 -B "$P" freeze --parent-go \
      --formal "$FORMAL" --port "$PORT" --register "$REG" --dest "$OUT" \
      --exclusion "$EXCLUSIONS" --exclusion-sha "$EXCL_SHA"

    # freezeの33/33・入力署名を親で再読。問題があれば代替入力なし。
    read -r MANIFEST_SHA _ < "$OUT/frozen/manifest.sha256"
    flock -x "$COMMON_LOCK" timeout -k 2s 358s taskset -c "$CORE" \
      env AHC048_MEDIUM_MATCH_LOCK=held python3 -B "$P" run --parent-go \
      --formal "$FORMAL" --port "$PORT" --register "$REG" --dest "$OUT" \
      --manifest-sha "$MANIFEST_SHA"

前半の外側85秒、後半の外側360秒は運用上限。取れていない排他を env 名だけで宣言しない。入出力、除外、発行全genのseed/メタ、solver stdout/stderr、judge stdout/stderr、caseごとの実行環境・成績・異常・SHAは run 木に残る。中断やタイムアウトは上書き・再測定・母数外しをせず、部分保存。 `scored/summary.json` の公式/独立、適用外、各腕の最悪、上端の符号を読むまで結果は未判定。通っても正式2,000や他の腕を起動しない。

変更なしの試作：C++照合の実行体は次の同時間でも同一（コンパイルし直さない）。現時点はこのファイルとランナーの**準備のみ**。新規入力の発行・選出なし。追加計算も履歴閾値調整も行わない。
