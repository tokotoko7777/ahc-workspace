# AHC048 q16 Morton：本番2,000の前登録（正式未実行）

固定した旧106位相当をA、単体MortonをDとする。別の自然33×3の事前門は、全99公式/Rust・独立BFS/bit一致、D対両対照26勝1分、全27完成、上端8勝1分、非適用6同点。最大実壁2.390109秒。独立ゲートは順位比較ではないので、今回は**真正2,000は別承認で1回のみ**。この前登録時点で本番入力・順位行列・先頭試走を開かず、gen/solver/vis/コンパイルおよび提出を行っていない。

## 資産・採点・根拠

- A: 署名済みの旧 `audit-cases.csv`（SHA `2b0854d99d3e261a255012e8420bb20403ada713b5438c9b4f7fc9a89423df36`）の `new_valid_cost` を使用。全2,000公式・独立合法、絶対合計303,227,882、相対242,684,049,785、106位相当。退役 `old109_cost` を使わない。Aは一切再走せず、Aのworker、壁/CPU、出力SHA、旧分岐の選択/完了を記録。旧106の元の共通最小は歴史値から変更0。
- D: 単体GNU C++23 Morton source `5e6da34106940d384d7e842bc53292d83b7e6a250a0ea1da3a67a82aec6437d4`、実行体 `3d941c9128619216cc116c78a22994f48da146bd7a21c860f8d9314ea8ab0cbb` を同じまま。リビルドしない。本番は既定同等の `q16-portfolio 0`、提出用の無引数は別の独立例で確認。O3 pragma内蔵・拡張依存/引数不要・提出操作なし。
- 歴史1,205出場者の公式数値行列、順位、公式seed、全入力メタを旧K6真正のSHA（ランナー定数）で照合。[公式問題・採点](https://atcoder.jp/contests/ahc048/tasks/ahc048_a)、[最終順位](https://atcoder.jp/contests/ahc048/standings)。他参加者のコード/解説は読まない。数値行列の元首位 montplusa **1,129,730,769,846**、公式歴史最小から署名前の順位を再現。真の入力は旧と同じファイル/seed/順、全単独SHAと連結順序のSHAも後段で確認。再生成しない。
- 各真正入力iで \(m_i=\min(\text{全歴史の有効な絶対費用},A_i,D_i)\)。A、D、歴史1,205すべてに同じ \( \mathrm{round}_{\rm half-up}(10^9 m_i / C_i) \) を適用。不正/欠測の費用は有効値に入れず相対0。整数の分子倍化式と整数除算余り式の一致を全セルで確認。AとDはいずれも歴史順位表への疎結合比較で、Aを候補Dの敵として二重に足さない。厳密に上回る時だけ1位超え、同点は別。全D合法/完走でなければ数値が上回っても立証扱いにしない。

## 単独と無引数、真正の順序

- 先に既に凍結された別自然ゲートからIDのみで選んだ `K0-T0-D0,K1-T1-D1,K2-T2-D0,K2-T2-D2,off-short,off-long,off-K6` を使用し、旧独立soloの `K4-old-on,K5-old-on` を追加。計9固有の**非真正**。CPU6単一、全公式/独立、壁≤2.60秒、q16適用4すべて完成、K4/5/6既存候補の旧完了も要求。既定引数で走らせた先頭の非真正1件を別にD引数なしで1回、配合/盤面ハッシュ・作業が同じ、1000提供完全、選択の厳密な規約は各出力について検査し、選択有無とstdout SHAは記述的に保存する。実時計の出力バイト一致は一切強制しない。合計10実行。真正の先頭でも本番の一部でもない。単独門不通過はそのまま停止。
- 明示的な別Go・排他・単独10の署名後のみ真正preflight。続く真正のDは既存と同じCPU 0–6、ordinal mod 7、各worker内昇順で1回だけ。Aの署名にあるworker割当と一致。ソルバmonotonic壁3.0秒未満、3.15秒の外部打切り、公式Rustと独立BFS/bitは別処理。どの失敗もログ・出力・0得点を保存し、再実行/母数削除なし。7CPUで約11～13分＋採点監査の見込みだが実行時のみ判定。
- K4/5/6の有効境界、mode、候補数・完了・実選択・既存コスト整合、候補q16が重ならないことを検査。q16は **K15–20/T14,000–23,999** のみ、支持1〜3とP≤23・整数の上/下界一致・P/B/V/O・追加材料・全1,000を確認。採択が厳密改善か、新候補が失敗したら旧か、整数台帳と実動作も照合。配合のtie順位、旧の絶対時間起点、100msと全体2400msは変えない。
- 対象外、K4/5/6、短T/長T、q16範囲と上端、採択/非採択ごとに分け、出力同一数、A/ D絶対・相対、旧分岐の完了・壁/CPU分布、最悪、2,000出力/採点SHAを保存。旧Aとは別時間の走行なので、対象外の時計や出力の違いは**因果的な高速化/劣化の証拠にしない**。D自身で生成した旧候補との差は診断にとどめ、Aの代用にはしない。

## メタだけ→単独→批准→真正→検算のコマンド

`$FORMAL`=旧K6真正stage、`$MORTON`=凍結Morton固定QA stage、`$GATE`=完了Morton33×3 stage、`$HISTORY`=旧正規のrender-formal（archive/cases）。親が実行する場所で以下のCommon配列を使う。準備だけなら実行体や真正の入力を起動/展開しない `unit` と `seal` だけ。すべての書込先は新規。正式2,000は後述別Goまで起動しない。

    C=(--formal "$FORMAL" --morton "$MORTON" --gate "$GATE" --history "$HISTORY")
    python3 -B q16_morton_formal_assets.py unit
    python3 -B q16_morton_formal_assets.py seal "${C[@]}" --out "$PREP"
    SOLO_PLAN_SHA=$(sha256sum "$PREP/solo10.csv" | cut -d' ' -f1)

単独だけを親が承認後。既知9＋無引数1のほかは触らない。標準環境LC_ALL=C、OMP/BLAS内部スレッド1。ここで真の共用flockを保持する。

    flock -x "$COMMON_LOCK" taskset -c 6 env LC_ALL=C OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1 MKL_NUM_THREADS=1 \
      AHC048_MORTON_APPROVAL=approved AHC048_MORTON_LOCK=held \
      python3 -B run_q16_morton_formal.py solo "${C[@]}" --prepared "$PREP" --out "$SOLO" \
      --solo-go --solo-plan-sha "$SOLO_PLAN_SHA"

    SOLO_PROOF="$SOLO/solo-proof.json"
    SOLO_SHA=$(sha256sum "$SOLO_PROOF" | cut -d' ' -f1)

ここで単独結果のpass・無引数・旧K4/5/6を親が確認し、**真正2,000の別Go**が必要。前検査と正式走行を同じ共用ロックで行い、その間に生の公式入力を読む他作業をしない。下記はロックを保持する親シェル内のコマンド。環境変数の文字列はロックや承認を代替しない。

    export LC_ALL=C OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1 MKL_NUM_THREADS=1
    export AHC048_MORTON_APPROVAL=approved AHC048_MORTON_LOCK=held
    python3 -B q16_morton_formal_assets.py preflight "${C[@]}" --out "$CHECKED" --formal-go \
      --solo-proof "$SOLO_PROOF" --solo-sha "$SOLO_SHA"
    FCSV=$(sha256sum "$CHECKED/formal.csv" | cut -d' ' -f1)
    FLOCK=$(sha256sum "$CHECKED/formal-lock.json" | cut -d' ' -f1)
    taskset -c 0-6 python3 -B run_q16_morton_formal.py formal "${C[@]}" --out "$BATCH" \
      --prepared "$CHECKED" --formal-go --solo-proof "$SOLO_PROOF" --solo-sha "$SOLO_SHA" \
      --formal-lock-sha "$FLOCK" --formal-csv-sha "$FCSV"

完走後だけ、再実行しない監査。時計の必要な別研究に枠を譲れるなら、ロックを解放して監査を行う。中断/worker異常時は部分保存して順位未判定、再走や代替は禁止。

    python3 -B audit_q16_morton_formal.py "${C[@]}" --prepared "$CHECKED" --batch "$BATCH" \
      --out "$AUDIT" --parent-done --formal-lock-sha "$FLOCK" --formal-csv-sha "$FCSV"

Aの署名済み絶対費用、正式chrono条件、古い順位の数値、ピンのみをこの準備で確認。合成で相対丸め・invalid 0・共通最小・新旧トレースの照合は通過。本番の位取り、最上位改善、提出用無引数の実行条件はまだ実行済みと主張しない。
