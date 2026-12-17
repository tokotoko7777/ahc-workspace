# Q20 480 ms 人工シャドー v2：時計前の旧証拠 pin を共通化

**時計の再実行無し。** v1 の全12腕の試験は不成立のまま、先に計測していない space15 の L/U も分母から除かない。v1 のコードと失敗の記録を上書きしない。

## 不成立の根拠

v1 の C++ SealPin が space15 の旧出力 FNV を 1732559915045562736 としていた。凍結旧 manifest の old_fnv、旧 capsule header、および probe の旧 raw 検証後に期待していた正しい値は 9541700058047223319。旧 raw の SHA f951bbb1c72a316b0fb296f39ad3313e875587cb1f6f88723fe8be598a4eab25 と capsule SHA 164fd3312666974279d20fabe57389bd82f2c02f5474d9eb265c84bd9aed1a72 は v1 前処理でも v2 静的照合でも不変。v1 の fixture 出力固定照合は C++ probe の compiled metadata 検査を呼んでおらず見逃した。space15 L/U は旧証拠の同一性を確認する地点で RC2・stdout 空、stderr は Q20S480_FATAL old_pin_metadata。v1 全結果の summary SHA e8b054e2875083a301aefeb180658c5efab5029939d6ef402abbc30682073729。全分母の結論は得られていない。

## 修正範囲

- 旧の metadata 値は space15 の旧出力 FNV だけ修正。Native の全6行の fixture, path, handoff, expected score, warm, O, V, 旧 FNV, 入力 FNV を凍結 manifest と静的比較し一致。何も再捕捉しない。
- native probe と pin-check は同じ prepare_pin を通し、CPU、旧 capsule、元の pin()、人工 q20 frame/FP 入力を一つの経路で検査する。pin-check は時計オブジェクトを構築しない。runner は既存 SHA 検査後、全6の native pin-check 標準出力を完全一致で照合する。
- pin-reject space15 は正しい同一 capsule を用い、その検査だけ native の期待値 FNV を XOR 1。違いを認識する同じ prepare_pin から RC2/空 stdout/厳密エラー文字列を要求。単なる改竄 capsule のハッシュ破損ではない。正常6と反転1が一つでも不一致なら、実時計は1回も開始しない。前処理の台帳 native-pin-preflight.json と生ログも保存する。
- old cert の v1 バイト、Q20探索、採点幅、同じ絶対 480 ms の開始から戻り後まで、人工条件・腕・順は変更なし。候補選択は無しのまま。別の時計、自然、公式、現行 solver、Git は今回対象外。

## 静的結果と無時計再現

CPU6 + 実共用 flock で当該 v2 の GNU C++23 構文検査は合格。独立 Python の全6 input/old/capsule SHA と native 全行照合、runner の模擬3通り（全体合格、一つ正常pin失敗、故意の破損を誤受理）も確認。native v2 のリンクと正常6・故意1は親が下記の無時計コマンドで確認する。

v1 と同一 SHA の bundler に v2 driver を渡して新ディレクトリに組み立てる。旧の結果と同じディレクトリを使用しない。

    python3 -B bundle_q20_s480.py --matrix "$FROZEN_MATRIX_TU" --live-v1 "$FROZEN_LIVE_V1" \
      --topology "$FROZEN_U_MASK_TU" --driver q20_s480_driver.inc \
      --out q20_s480_artificial.cpp
    sha256sum q20_s480_artificial.cpp
    (
      set -e
      flock -x 9
      taskset -c 6 g++ -std=gnu++23 q20_s480_artificial.cpp -o q20_s480_artificial
      taskset -c 6 python3 -B run_q20_s480.py unit-preflight ./q20_s480_artificial \
        "$OLD_EVIDENCE" unit-preflight-v2 --source q20_s480_artificial.cpp \
        --source-sha 24b3a6da7bd0fb991863a58800911939925bfe3ede6d65ebdb4c4369a4e510c8 --lock "$LOCK"
    ) 9<"$LOCK"

unit は既存26をそのまま、fixture SHA6、native pin6合格、故意1拒否。時計の run-authorized はこの工程に含めない。
