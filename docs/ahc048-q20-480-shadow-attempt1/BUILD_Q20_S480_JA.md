# AHC048 Q20 480 ms 証明シャドー：人工専用 TU の組立・無時計 QA

静的規約は先の METHOD_Q20_480_PROOF_SHADOW_JA.md。今回は研究用別 TU のソース、親の runner、固定無時計 unit を組み立てた。現 105、v1、正式・自然・入力発行、Git に手を触れていない。コンパイルについては祖先版で -fsyntax-only が合格。最終版の戻り後の追加 fence は正確な TU SHA で静的に組み立て直したが、共有ロックが使用中だったので改めて構文検査を試すことなく渡す。リンク、unit、本物の 480 ms、公式はいずれもこの担当では未実行。

## 差分

- 凍結した旧四腕 matrix から変更幅を限定する。旧濃度区間 q20cert の namespace 全体は元 v1 と完全 byte 一致、TimeGate は matrix と完全 byte 一致。旧 capture main・従来の選択/出力経路を切り出さず残すのではなく、物理的に TU から除く。固定 MU の候補順・正準 tie・支持・物理は元テンプレート、片方の仕事を変える新機能なし。
- 全候補がそろい、H/V/O/T/配列 size を確認した後だけ CandidateRaw に std::string を noexcept move。時計を分け直さない。OldStdout の constructor は独立の Sealed だけを取り、CandidateRaw からは deleted。probe は新の proof の成否を一切見ず old を stdout に書く制御フローだけ。旧出力は stdout 側、証拠候補は時計後に stderr へ Q20S480 JSON 1 行と length-known raw のフレームで送る。子は実ファイルを作らない。
- U の raw 読取・U 鎖・整数・機械量の 3 フェーズに同じ TimeGate の poll を差し込む以外、既存の構造・算術を保持。U の strict FP は push/pop 内のみ。L は元 proof の old/new、U は元 proof の old と新だけ U。raw 自体や phase の拒否、raw 遅れ、proof 遅れ、区間不一致、合法性の未判定、値が同点で比較しないケースを区別。選択は型として存在しない。旧 SHA / 候補 SHA を計時中に計算しない。旧が既に捕捉した実数以外に 480 ms を足さない。
- 自然入力対応の CLI はない。fixture/probe ID は固定 6 のみ、probe が読み込む stdin は旧 capsule。親が事前固定 manifest、入力のバイトsha、旧 raw/capsule SHA、構造 O/V/H、実ロック同一 FD と CPU6 を検査する。L/U 両方の旧 bytes が実際に返らなければ失敗（親の old コピーを成功へ計上しない）。親が送信された raw を exclusive-new に保存し、先に受信生ログも残す。

## 無時計人工 QA の予定値

1 杯・4 色の固定人工。旧は 0 色のみの隔離セルで cost 867、Q20 は 4 正重み各 5、D=10、cost 31。L/U の完成 raw はバイト一致し、二つのモデル上だけ厳密改善、stdout は両方旧の bytes。
- 13 cut：生成の setup・三色・四色・render は候補なし、seal・old・legacy-new・U各相・比較/fence は完全 raw を維持する。
- 5 例外：old allocation、legacy exception、U 専用拒否、both allocation、fence exception。旧保持、raw は完全保存、proof は未完。
- null/空 raw 2、遅い raw と形外 raw 2、数学同点 screen と旧予想値不一致 2。後者の不一致は新がモデル上読めても比較は採択不可。
- 計 26 試行の旧 bytes をメモリストリームで照合し、時計呼出しに依存しない。単体の stdout は空、stderr に Q20S480_UNIT JSON 1 行。これは検査コードと期待値であって、実行済みとの意味ではない。

## 親での無時計再現（時計の Go は別）

実行場所は新しい stage。凍結 matrix と topology と元 v1 の 3 ソースを使う。OLD_EVIDENCE は previous old-freeze.json と old/{mono15,space15,cluster15,mono20,space20,cluster20}/capsule があるディレクトリを指定する。共用実ロックは現在の環境の benchmark.lock を使用する。下記は単体＋fixture SHA の前処理だけで実プローブを起動しない。

    python3 -B bundle_q20_s480.py --matrix "$FROZEN_MATRIX_TU" --live-v1 "$FROZEN_LIVE_V1" \
      --topology "$FROZEN_U_MASK_TU" --driver q20_s480_driver.inc \
      --out q20_s480_artificial.cpp
    sha256sum q20_s480_artificial.cpp
    (
      set -e
      flock -x 9
      taskset -c 6 g++ -std=gnu++23 q20_s480_artificial.cpp -o q20_s480_artificial
      taskset -c 6 python3 -B run_q20_s480.py unit-preflight ./q20_s480_artificial \
        "$OLD_EVIDENCE" unit-preflight --source q20_s480_artificial.cpp \
        --source-sha cd361245c96d8840c9bbceb0a24d6e28b07c0e9b2a36bbe3116f277ff4db0c9e --lock "$LOCK"
    ) 9<"$LOCK"

旧候補を改めて走らせない。run-authorized は別途の承認後のみ。公式ビルド pin は引き続き無しで、仮に入手してもこの人工専用 TU に選択経路は追加しない（旧 stdout、official_score/rank=null）。
