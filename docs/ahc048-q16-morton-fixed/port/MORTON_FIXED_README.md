# AHC048 q16 Morton別TU：固定仕事のみ

現106位相当版、旧q16 KD単体、正式素材を上書きしない。**q=16、全支持≤3の候補、タイ順位、CMY整数と丸め、P/V/O、配管、時間入口、K15–20/T14,000–23,999** は移植前と同じ。既知18を固定再現にだけ使う。自然gen、新規時計測、公式2,000、Git書込なし。

- 5bit×3の軸格子で点を数え、32,768葉を累積、Mortonで連続散布。実点AABBとランク最小値を占有階層に合流。旧の全レシピsortおよびKD分割なし。全同座標の箱は1点で代表できる。32点を超える非単色座標の葉の中だけ、元順序の**32点の固定箱**を作り、同じ厳密下界で枝刈りする。葉内でもsort/ハッシュ/探索幅を足さず、O(M+32³)構築。旧 `KD` は固定テストの独立対照として残し、ライブ分岐で一切作らない。
- 比較は `(整数二乗距離, 32bitの旧支持/色/量順位)`。箱下界の組が現最良以上の時だけ捨てる。距離だけの同点枝は順位が小さければ残す。重複点は保持しても順位は変わらないため、 `unique=0` を「値なし」として、 `grid_occupied/grid_max_leaf` と区別する。
- `grid_count/prefix/scatter/merge/tile_build_points` は構築、 `grid_box/visit/leaves/point/tile_test/tile_pruned/equal_pruned` は検索。旧chargeと速度倍率に直接使わない。各段の中断チェック、同じ100ms・全体2400ms、完成旧を保持した場所から開始、完成候補の最後の同じ選択だけ。未完の配合・途中盤面はstdoutへ出さない。
- 固定probeだけに `AHC048_Q16_MORTON_QA` の人工中断注入口。点の建設中、検索ノード下降中、H31の16提供後の描画中を意図的に切り、同じ `solve` が候補無効を返すことを確認。`select` は何も出力せず、元完全合法な445点盤面を戻す。人工の時計ではなくカウンタ/呼出位置で再現。ライブ単体TUでは注入口はプリプロセッサで消える。

## 親stageでの組立・固定QA

`$PREVIOUS` は前回の `q16-medium-port-root.*`、`$FORMAL` は保護106の元stage、`$FIXTURES` は以前のq16合成群、`$FIXED_RUN` は既知22固定stage、`$VIS` と `$EXACT` は公式Rust・独立整数。旧テスト `$VERIFY_V2` はtoy意図分離済みSHA `ba90bc5c35d1160e83130bc3a22325d0c3f23fc3c7a46542b0ee3a9c3b9558b8`。旧knownは `$PREVIOUS/proof-known`（summary `2df0c282…f76d`）。下記は親が共通排他と1CPUを握ってから、出力先をすべて新規にして実行。壁時間は中止監視のみ、優劣の計測はしない。

    python3 -B assemble_q16_morton.py solver --previous "$PREVIOUS" \
      --grid q16_counted_morton.inc --base "$FORMAL/src/k6_optin_single.cpp" --out q16_morton_single.cpp
    python3 -B assemble_q16_morton.py fixed --previous "$PREVIOUS" \
      --grid q16_counted_morton.inc --grid-probe q16_morton_probe.inc --out q16_morton_probe_single.cpp
    sha256sum -c GENERATED_TUS.sha256
    g++ -std=gnu++23 q16_morton_single.cpp -o q16_morton_portfolio
    g++ -std=gnu++23 q16_morton_probe_single.cpp -o q16_morton_fixed_probe

    python3 -B "$VERIFY_V2" toy --out proof-toy --fixtures "$FIXTURES" \
      --probe ./q16_morton_fixed_probe --vis "$VIS" --exact "$EXACT"
    python3 -B verify_morton_fixed.py toy-cuts --out proof-cuts --fixtures "$FIXTURES" \
      --probe ./q16_morton_fixed_probe --vis "$VIS" --exact "$EXACT"
    python3 -B "$VERIFY_V2" known --out proof-known --old-run "$FIXED_RUN" \
      --probe ./q16_morton_fixed_probe --vis "$VIS" --exact "$EXACT"
    python3 -B verify_morton_fixed.py compare-known --out proof-compare \
      --kd-known "$PREVIOUS/proof-known" --port-known proof-known
    python3 -B "$VERIFY_V2" modes --out proof-modes --old-run "$FIXED_RUN" \
      --old "$FORMAL/bin/BD-optin" --candidate ./q16_morton_portfolio --vis "$VIS" \
      --old-src "$FORMAL/src" --k45-metadata "$FORMAL/run/solo-gen/solo.csv"

期待：toy従来3バイト/4合法/1意図的非法、Morton人工96で旧KD＋全走査の完全一致（同座標K20・共線の密葉・狭い色幅・タイ順位を含む）、3種類の中断は旧出力完全一致＋公式/整数445、既知18のテープと物理出力も旧KD双方と同一・公式と整数一致、A/同計算影/Dは既知2＋非適用6で従来の固定動作。T上端や高Kの速さ・採否は、この固定仕事から結論しない。

この子stageでは旧ソースのSHA検査と無書込みTU合成/出力SHAまで。C++のコンパイルや上の試験結果は未確定。人工前案79問のPython検証と、ここで追加したC++密葉・切断テストは別記録。
