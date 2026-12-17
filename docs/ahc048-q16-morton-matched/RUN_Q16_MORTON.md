# 新規発行と同時間実行は別の承認を待つ

`$OLD_GATE` は前回のq16中T stage、`$PORT` はMorton固定QA完了stage、`$FORMAL` は保護A＋公式/独立の元stage。準備は `python3 -B run_q16_morton_gate.py unit` とコード・二値SHAの確認のみ。以下は親が個別にGoしたあと。CPU1本と共有flock、各出力先は未作成のもの。

    python3 -B merge_morton_exclusions.py --base "$OLD_GATE/excluded" --frozen "$OLD_GATE/run/frozen" \
      --issued "$OLD_GATE/issued-all.csv" --out "$EXCLUSIONS"
    EXCL_SHA=$(sha256sum "$EXCLUSIONS/inventory.json" | cut -d' ' -f1)
    P=run_q16_morton_gate.py
    REG=PRE_REG_Q16_MORTON.md

新しい同時発行があれば上段に `--extra-seeds/--extra-raw/--extra-canonical` を追加し、候補が一つも評価される前の最新SHAを固定。

    flock -x "$COMMON_LOCK" timeout -k 2s 83s taskset -c "$CORE" \
      env AHC048_MEDIUM_MATCH_LOCK=held python3 -B "$P" freeze --parent-go --dest "$OUT" \
      --formal "$FORMAL" --port "$PORT" --register "$REG" --exclusion "$EXCLUSIONS" --exclusion-sha "$EXCL_SHA"

    read -r M _ < "$OUT/frozen/manifest.sha256"
    python3 -B audit_morton_frozen.py "$OUT" --manifest-sha "$M" --runner "$P" --register "$REG" \
      --issued-out "$ISSUED" > "$PRESCORE_LOG"
    ISSUED_SHA=$(sha256sum "$ISSUED" | cut -d' ' -f1)

ここまでで採点前SHA・全発行・33/33と順を検査。第一stageが未判定ならその入力を補充しない。第二stageは親の別のGoと実flockを待つ。

    flock -x "$COMMON_LOCK" timeout -k 2s 358s taskset -c "$CORE" \
      env AHC048_MEDIUM_MATCH_LOCK=held python3 -B "$P" run --parent-go --dest "$OUT" \
      --formal "$FORMAL" --port "$PORT" --register "$REG" --manifest-sha "$M"

    # 99腕の完走と実解放が判明した後だけ。公式の再起動なし。
    python3 -B audit_q16_morton_gate.py "$OUT" --manifest-sha "$M" --parent-done \
      --issued-ledger "$ISSUED" --issued-sha "$ISSUED_SHA" --out "$AFTER_AUDIT"

真の共有排他は環境文字列だけでは代替できない。過時間・違法・停止・未完を残し、間引き／再実行／正式起動しない。前読戻しは採点器を起動せず、後読戻しは保存済みのSHA・出力文法・公式logと各条件だけを再集計する。
