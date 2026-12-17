# AHC048 既知長T9の Q20・選択4色: 固定仕事での診断（採否・時計・順位ではない）

## 今回固定したもの

- 過去Q10/Q20跨ぎ試験と同じ長T9全件。K15–20、T24,000以上、H1,000。新しい生成・差し替え・対象のD条件化なし。この段は未使用セットではない。Q20の完成3色ベースライン612,649、過去捕捉106位版515,043は別系統の参考。現105位相当の長Tを採り直したとは言わない。
- 先行の理想上界は、候補杯の色誤差を全てゼロにして材料が同じでも上位64で549,496、128で496,864、256で404,114。64が旧参考を厳密に超えるには少なくとも34,454点分の材料改善も必要。実行可能な配合や手数を保証しない。64は機構の対照、256は探索上限とする。
- 以前の旧Q20出力の署名付きケース別誤差平方から、各入力の正誤差大→杯ID小で上位256を封印。探索はその順だけ。64が256の厳密なprefixであり、対象内の実問も比較。優良ケースの事後選びなし。seal SHA: 61bf4ef0c34cbb9202cc8de9f3a976ce8ea1685d5a075fd64723289a7c527c9d。
- 元のQ20・3色の厳密配合と27レーンは変更しない。旧実行体の全杯配合・全バイトのSHAと一致確認。4色候補は人工で照合済みの旧3色補完アンカー+他色、および近い6色の全4組の和集合、最大32組だけ。候補内では正確な整数線射影（上界同値を排除しない）。全4色空間の最適とは言わない。正確な色誤差改善がなければレシピは3色のまま。
- 同時8ドーズ、24ロット・保留14は別の人工C++で確認済み。材料は色別の累積使用量を20で割り切上げた注入数、原色残量保存。領域・分母・色順・Tは共通。Dは本物の費用合計だけに使用し、候補の抽出・配合・順序には使わない。

## fixed work と操作・材料の切り分け

1. 元のQ20で完成した3色出力を先に保持。実研究バイナリはこれを破棄しない。元3が完成しなければ純色合法出力を守るが、当該腕は有効な比較でなく未判定。
2. 指定上限の先頭候補だけ厳密検索。上限64なら最大2,048組・313,344整数線・626,688距離候補。上限256なら8,192組・1,253,376線・2,506,752距離候補/入力。枝刈りの境界式は別カウンタ（粗い上限479,232/1,916,928）。構築時間・自然の時計を表す値ではない。
3. 実調査したprefixについて1,2,4,…および最後まで、正改善置換をまとめる。64/256共通のprefixを同じ配合にし、同じ置換集合になるprefixは省略。順次更新は色平方根の厳密区間の和だけ。全ロット計画はprefixごとに最初から取り直す。1杯変更で下流の跨ぎが H−1 増える人工例（9杯 O55→135）があり、1杯ごとの定額壁予算やprefixのO単調を仮定しない。
4. 整数残量だけで left/split/release と再貸出 R まで確定。操作の下界 L=H+V+left+split+release、上界 U=L+3R。L>T は render せず棄却。U≤T はこの手順で余裕証明、跨ぐものは判定せず実rendererに回す。ただし材料/色誤差で旧に劣るなら実rendererは回さない。候補費用が厳密に旧より良ければ、U≤Tでも最終的には必ず実rendererで完成。実T拒否は先に足りなくなった opcode/壁区分、T到達までの H/V/left/split/release/reset、予約済み跨ぎを別記する。
5. 費用は 1+D(V−H)+round(色誤差)。平方根は1e−12単位を整数で挟み、ケース全体で1回だけ丸める。旧と同点・丸め不明・計算異常・操作上限では旧を維持。費用が厳密に下がる完全な合法案の最小だけ採択、同費用の改善prefix間は小さいprefix。案件しだいのT再設定やD係数はなし。OSの監視で終了した腕は欠測であり、途中出力を採点しない。

## 比較と証跡

親で別途実行承認された場合のみ、全9×2を各ケース交互順で一回。旧Q20刻みの3色は過去の完走・公式採点済み署名出力を検証して比較し、実入力バイナリ内でも同じ旧3色を生成する。各最終出力を公式Rust、既存独立BFS/bitset、原色別のFraction再生で検査。加えて全prefixの出来高・材料・操作区間を独立の整数ロット会計で再計算。内部候補すべてを公式で採点した、とは言わない。最終で旧を保持したときはバイト一致。
候補の組と仕事数・レシピを含む共通64prefixのdigestを全件保存・比較。共通prefixの内訳や実rendererの判定も同じでなければ異常。両腕完走なら256の候補集合は64を含み、費用が64より高いと異常。欠測は0点／旧点で穴埋めせず、全9の比較未成立とする。出力・原色・色誤差・操作・消費枠・最初の不足資源・入力SHAを台帳と別保存。首位比較や採用に使わない。

## 再現

ART4は人工4色で親が検証した q20-select4.IQ4yEFva、OLD は q20-known9-fixed.tXnbcfW9。これらの凍結元へ書かず、別stageにファイルを置く。下のC++リンク、人工smoke、既知9はいずれもこの引継ぎでは未実行。静的組立とメタ準備のみ完了。

1. 静的組立・封印照合（既知9の本体や公式を開かない）:

    set -euo pipefail
    W=/absolute/path/to/frozen-artifacts
    OLD="$W/q20-known9-fixed.tXnbcfW9"
    ART4="$W/q20-select4.IQ4yEFva"
    python3 -B assemble_q20_four_fixed.py --base "$OLD/q20_u_fixed.cpp" --fragment "$ART4/q20_four_search.inc" --entry q20_four_fixed_main.inc --output q20_four_fixed.cpp
    python3 -B q20_four_fixed_known9.py prepare --workspace "$W" > read-seal.json
    cmp q20-four-fixed-known9-seal.json read-seal.json
    sha256sum -c Q20_FOUR_KNOWN9_SHA256SUMS

2. 親が別途許可すれば共有排他・CPU7でGNU C++23厳密ビルド、自然も公式も使わない人工入口:

    exec 9</workspace/shared/ahc-matched-benchmark.lock
    flock -nx 9 || exit 73
    taskset -c 7 g++ -std=gnu++23 -Wall -Wextra -Wshadow -Werror q20_four_fixed.cpp -o q20_four_fixed
    taskset -c 7 python3 -B q20_four_fixed_entry_smoke.py --workspace "$W" --previous "$OLD/q20_u_fixed" --binary ./q20_four_fixed --include-270 > artificial-smoke.json
    flock -u 9

3. さらに比較を明示承認した場合だけ、同一ロックCPU7で作業。上限は比較時計でなく運用中止だけ。計算を延長して完走率を見かけよくしない。README等へ旧105の採用を上書きしない:

    BIN_SHA=$(sha256sum q20_four_fixed | cut -d' ' -f1)
    exec 9</workspace/shared/ahc-matched-benchmark.lock
    flock -nx 9 || exit 73
    timeout --signal=TERM --kill-after=2s 140s taskset -c 7 python3 -B q20_four_fixed_known9.py run \
      --workspace "$W" --source q20_four_fixed.cpp --binary ./q20_four_fixed --binary-sha "$BIN_SHA" \
      --seal q20-four-fixed-known9-seal.json --seal-sha 61bf4ef0c34cbb9202cc8de9f3a976ce8ea1685d5a075fd64723289a7c527c9d \
      --dest run-fixed-known9 --approved-known9-four-fixed
    flock -u 9
    python3 -B q20_four_fixed_known9.py readback --dest run-fixed-known9

既存の公式2,000・自然新seed・時計比較・外部提出はこの手順に含まない。
