# AHC048 Q20選択4色：同じ局所候補の512 / 1000窓を調べるための静的準備

## 基準と境界

同一の既知長T9で、全18腕合法だった旧診断: 3色612,649 → 64杯586,996 → 256杯546,127。256は対64に8勝1同点、別系統の過去106位版515,043に2勝7敗で不採用。256の色誤差475,952・材料70,166・実O155,257、最終Oは16,931〜17,423、各Tに対する最小余裕8,016。現105位相当の時計・順位を更新する証拠ではない。

既存256のC++ source、binary、前回比較のseal/execution/summary、9個の署名付き256 arm、候補digestを別々に固定。今回のTUは引数の上限だけ512・1000を追加した3箇所変更。逆適用した旧TU全バイトを検査する。32組カタログ、整数射影と丸め、Q20・27レーン、色の走査順、3色保護、全prefixに対する厳密費用比較、Oガードはそのまま。旧3色も256本体・出力も上書きしない。高Dの材料配合交換を混ぜない。

上位512と、正の旧誤差がある全杯（最大1000）を別腕とする。旧誤差大→杯ID小は既存の256と同じ。今回sealは旧3色の色誤差ファイルSHA・旧256の順位prefixと提案SHAを先に固定。他の既知入力・過去配合・出力の生データは静的準備で開いていない。別途許可された実行段だけ、署名済み旧平方誤差を確認して拡張順を再構成し、全9の新順digestを最初の変更候補実行前に封印する。256以前を変更したら停止。

| 調べる窓 | 4色組の最悪上限 | 2重み固定の整数線 | 距離候補 | 枝刈り境界の多項式 |
|---|---:|---:|---:|---:|
| 上位512全体 | 16,384 | 2,506,752 | 5,013,504 | 3,833,856 |
| 上位1000全体 | 32,000 | 4,896,000 | 9,792,000 | 7,488,000 |
| 257〜512だけ | 8,192 | 1,253,376 | 2,506,752 | 1,916,928 |
| 513〜1000だけ | 15,616 | 2,389,248 | 4,778,496 | 3,654,144 |

1組を固定すれば最大153整数線、1線最大2距離候補、18区間・1区間13多項式とした粗上界。実際の仕事・色だけ改善した件数は各窓に別集計。この数値に既存の3色基準構築・全テープ再計画・壁出力は含まず、時計値でもない。現在のT余裕を1杯の差分上限へ流用しない。色残量変更が下流の全巻跨ぎを変えるため、各prefixのOは全テープ再計画、材料とleft/split/release/resetおよびT余裕を別記。

## 共通prefixと欠測の規約

- 512→1000の共通範囲、256→両腕の共通範囲で、候補レシピ・探索カウンタのdigestと、同じprefixの全候補選別/積算O内訳・費用を照合する。旧以上の探索窓で完全な結果が悪ければ異常。同費用なら既存の小prefixが保存されるので、出力バイトSHAまで一致するはず。
- 旧3色全部一致、各腕最終出力のT・原色・公式Rust＋既存BFS/bitsetの一致は前の固定runnerを再利用。旧3/256の再採点はしない。外部停止・不一致・欠測は旧点や0で埋めず、全9の分母を維持し、未完走として分離する。両腕が揃うまで集計採否なし。
- 実行結果が十分でも次は別段。順位を言える正式同ケースを開く前に、同一実時間・強い旧105・同仕事影・未使用ケースに対する合法性と悪化門が必要。ここでは未知ケース、公式2,000、時計比較、提出、Gitを動かさない。

## 再現コマンド（後段の実行は親の別承認時のみ）

新stageに展開し、ARCHは変更しない。

    set -euo pipefail
    W=/absolute/path/to/frozen-artifacts
    ARCH="$W/q20-four-known9.KNWDv7el"
    python3 -B assemble_q20_four_wide.py --base "$ARCH/q20_four_fixed.cpp" --out q20_four_wide.cpp
    python3 -B q20_four_wide_known9.py prepare --workspace "$W" > rebuilt-seal.json
    cat q20-four-wide-known9-seal.part1 q20-four-wide-known9-seal.part2 > q20-four-wide-known9-seal.json
    cmp rebuilt-seal.json q20-four-wide-known9-seal.json
    sha256sum -c Q20_FOUR_WIDE_SHA256SUMS

GPU・計時なしの人工入口だけを検討するなら:

    exec 9</workspace/shared/ahc-matched-benchmark.lock
    flock -nx 9 || exit 73
    taskset -c 7 g++ -std=gnu++23 -Wall -Wextra -Wshadow -Werror q20_four_wide.cpp -o q20_four_wide
    taskset -c 7 python3 -B q20_four_wide_smoke.py --workspace "$W" --binary ./q20_four_wide --full1000 > wide-smoke.json
    flock -u 9

上記は同じ四面体を繰り返した人工。旧256と新256の出力同一、512/1000の追加prefixが本当に有効、ビルド差の分離を確認する。公式実入力なし。

実際の既知9×2を進める明示承認後のみ:

    BIN_SHA=$(sha256sum q20_four_wide | cut -d' ' -f1)
    exec 9</workspace/shared/ahc-matched-benchmark.lock
    flock -nx 9 || exit 73
    timeout --signal=TERM --kill-after=2s 140s taskset -c 7 python3 -B q20_four_wide_known9.py run \
      --workspace "$W" --source q20_four_wide.cpp --binary ./q20_four_wide --binary-sha "$BIN_SHA" \
      --seal q20-four-wide-known9-seal.json --seal-sha a14fc31f53da04964fd0074aa03905a37a20453f56c99da385f89b6fffc83f1d \
      --dest run-wide-known9 --approved-known9-wide-fixed
    flock -u 9
    python3 -B q20_four_wide_known9.py readback --dest run-wide-known9

各ソルバ12秒と外140秒は前回そのままの運用ガードにすぎず、比較時計や再試験で延ばす額ではない。ソース静的組立・署名メタ準備のみ済み。C++リンク、人工smoke、実入力、公式ツールはこの引継ぎでは未実行。
