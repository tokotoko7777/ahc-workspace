# AHC048 Q20: 配布Rustの再現規約（保存v2 12出力＋合成境界6出力）

**未実行。** 今回は公式ZIP・ソースの読み取りと既存人工のSHA照合だけ。現ホストに rustc/cargo はなく、Rust実行 0、ブラウザでの人工採点 0。Q20採択・現105版・正式・自然・Git変更なし。公式サイト/JS資産の再取得は試さない。

## 根拠と範囲

[AHC048公式問題文](https://atcoder.jp/contests/ahc048/tasks/ahc048_a?lang=en) の配布済み [Local version ZIP](https://img.atcoder.jp/ahc048/lI5DXOAV.zip) を使用する。既存のアーカイブのSHA256は 109dae9526eb761204d32060e6c8ef791688809be9eea5d1d9821ff1e5c402eb。公式パッケージ tools 1.0.0、Rust edition 2021。これはパッケージ版であって、開催当時の審査器ビルド・Rustツールチェーン・WASMの版ではない。下記の四つだけ読み出し、ZIPの in/ と seeds.txt は展開しない。追加の解法/参加者コード、gen、Web、外部採点は使わない。

| 公式ZIP内 | SHA256 |
|---|---|
| tools/Cargo.toml | 723b1e040999ddd3bf9f953ffd17a6985af57e4c20aca80872ddbe9cd19d5b16 |
| tools/Cargo.lock | 63ec541f74f952ca7269b130fef586e1962b0a076c410796785fe03da2b5c16d |
| tools/src/lib.rs | 06d45723d5927c0a7cee6cf0eebc7fcdef739e602c585b6137eec82bb6e5a762 |
| tools/src/bin/vis.rs（出典照合のみ） | d34cabca40ef9638a2ac9dd1a8d86a27b2d791e3f438586a5573f3a6c4181fd4 |

公式 vis は parse_output を通して vis_default を呼ぶ。公式 lib の vis_default → vis は出力の全操作数を compute_score_details に渡す。CLI vis の Score = 0 はエラーの表示でもあり、終了コードだけでは区別できない。そこで既に凍結済みの薄い自作CLI q20_official_artificial_driver.rs を別 bin として追加し、**同じ未変更の公式関数** parse_input、parse_output、compute_score_details を最終ターンで呼ぶ。番兵の T40_VOL / SECOND_CMY は公式 State.apply/state から取る。SVG生成をしないログ入口で、採点を作り直した実装ではない。第三者ソルバ/採点器は使用しない。

## 持ち運ぶ証拠

- V2 の fixed-shadow-v2 を読み取り専用で参照。summary.json SHA 2d2f0203b17abb290ab2af25e7020aef7dc7e0b8285f521fc315ca8f5375bd2d、old-freeze.json SHA b15b33feca07facafa0820597b9e87c279231694fd9e1fbae495be9d76cfee83。6 ID の同じ fixture.in それぞれに old.out と U/candidate.raw を一つずつ。L および U の candidate.raw は全6でバイト一致のため、Lを重ねて採点しない。旧探索も候補生成も再起動しない。
- 固定境界6の source roster planned-official-artificial-cases.json SHA 174389fbb8429b1f501368363a605ca29357d1b97d95e176f5708965508cba85。過去の safety.out SHA fc1ba3687b124dcb27afbd305ded21d85d53e09371b77060f28bbb7efbf8264f および以下の既存 Python を使う。配布入力/自然seedへの差し替えなし。
- q20_official_artificial_driver.rs SHA caa8161df90cdbb79e7f396aadfcb30f6998b38674b6cf429b44f9d5edb18107。
- prepare_q20_official_artificial.py SHA 3cee38de1fba7dd095ba99c5f53e9a842d9b2bcee07f35cc4ded0ecfd9ffc8c0。
- q20_ieee_mass.py SHA 22d762b6150c3852aba0b54b9d552460602ee25d504b4db847341436918ae6aa。
- q20_integer_failure_replay.py SHA 9c27f54c4cb1ab925bdbd63d4d43465bdd950ee27651caf0c18921a9bc1fd48a。
- prove_q20_machine_artificial.py SHA 8139939225739a9f23e9e8deb396f996c9b963bf797915c284769c89f498d6f0。

このノートと同封の expected-native-12plus6.json に入力/出力 SHA、V/H/O、**未測定の**期待整数を全18件固定。境界ファイルを将来作る場合は公式genでなく、この保存済み人工の再組立だけ。生成された18個の組のSHAが1個でも違えば、Rust runnerを開始しない。

## 対応ツールチェーンのある将来の実行方法

以下は実行が許された将来の手順。POSIX Bash (Windows は WSL) を想定、$WORK は新規ディレクトリ、$ZIP/$MASS/$SAFETY/$V2/$EXPECTED は上記の絶対パス。MASS は薄いRust driverと標本整理スクリプトが置かれた既存ディレクトリ。PATH の rustc/cargo が決まってから rustc -vV / cargo -V、ホストtarget、effective profile/flags、Cargoレジストリキャッシュ由来を保存する。Cargo.lock に従う公式パッケージの既存のロック済み依存がオフラインで揃わなければ中止。ロックを作り直したり別depsへ替えない。ツールチェーン自体の既知の版がないので勝手に開催当時版として選定しない。

    set -eu
    test ! -e "$WORK"
    mkdir -p "$WORK/tools/src/bin" "$WORK/log/v2" "$WORK/log/edge"
    sha256sum "$ZIP" "$MASS/q20_official_artificial_driver.rs" "$SAFETY"
    for m in Cargo.toml Cargo.lock src/lib.rs src/bin/vis.rs; do
      unzip -p "$ZIP" "tools/$m" > "$WORK/tools/$m"
    done
    sha256sum "$WORK/tools/Cargo.toml" "$WORK/tools/Cargo.lock" \
      "$WORK/tools/src/lib.rs" "$WORK/tools/src/bin/vis.rs"
    # 上表の四つと完全一致してから進む。
    cp "$MASS/q20_official_artificial_driver.rs" "$WORK/tools/src/bin/q20-official-check.rs"
    python3 -B "$MASS/prepare_q20_official_artificial.py" prepare "$SAFETY" "$WORK/edge"
    # edge/roster.json と $EXPECTED の境界6、V2 の12を全件SHA照合。
    # v2では各IDのL/U候補rawも再びバイト比較。同じ旧ファイルの上書きは禁止。
    (
      unset RUSTFLAGS CARGO_ENCODED_RUSTFLAGS RUSTDOCFLAGS CARGO_BUILD_TARGET
      cd "$WORK/tools"
      rustc -vV > "$WORK/log/rustc.txt"
      cargo -V > "$WORK/log/cargo.txt"
      cargo metadata --locked --offline --format-version 1 > "$WORK/log/cargo-metadata.json"
      CARGO_TARGET_DIR="$WORK/target" cargo build --offline --locked --release --bin q20-official-check \
        > "$WORK/log/build.stdout" 2> "$WORK/log/build.stderr"
    )
    sha256sum "$WORK/tools/Cargo.toml" "$WORK/tools/Cargo.lock" "$WORK/tools/src/lib.rs" \
      "$WORK/tools/src/bin/q20-official-check.rs" "$WORK/target/release/q20-official-check"

Cargo環境側のカスタム alias・CC/RUSTC wrappers・target/profile差・overflow設定・丸め環境が異なるなら「異なるローカル構成」と記録して同一条件に混ぜない。既定buildに fast-math、FMA強制、CPUネイティブ特化を追加しない。必要なら各関数の lowering を別調査するが、18一致で数学的な全入力保証を得たとは扱わない。

各出力は次の18だけ、旧と候補を同一入力で各1回読み込む。このコマンドは探索タイムベンチではない。異常はログに残して当該行を欠測/不一致として保ち、別データで埋めたり良い方を取り直したりしない。

    CHECK="$WORK/target/release/q20-official-check"
    replay() {
      stem=$1; input=$2; output=$3
      if "$CHECK" "$input" "$output" > "$stem.log" 2> "$stem.stderr"; then rc=0; else rc=$?; fi
      printf '%s\n' "$rc" > "$stem.rc"
    }
    for id in mono15 space15 cluster15 mono20 space20 cluster20; do
      replay "$WORK/log/v2/$id-old" "$V2/$id/fixture.in" "$V2/$id/old.out"
      replay "$WORK/log/v2/$id-candidate" "$V2/$id/fixture.in" "$V2/$id/U/candidate.raw"
    done
    for id in dry ghost_transfer ghost_capped mixed6_padded half_padded nonintegral_domain; do
      replay "$WORK/log/edge/$id" "$WORK/edge/$id.in" "$WORK/edge/$id.out"
    done
    # RC/stderr/H/O/V とSHAを別途全行チェックしたうえで:
    python3 -B "$MASS/prepare_q20_official_artificial.py" verify "$WORK/edge" "$WORK/log/edge" \
      > "$WORK/log/edge-readback.json"

## 受入ログ

1. 事前の18組SHA一致、v2の全6対で L/U 生raw一致、同入力の旧/新を両方含む。公式ZIP・Cargo.lock・lib.rs と診断driverの全SHA、実行体SHA、toolchain/target/flags、結果ログSHAを記録。SHA照合未済、環境不明、行欠損、trace一件でも未完なら **未判定/不通過**。ブラウザ/審査器データに置き換えない。
2. 18件全て RC=0、stderr 空、単一 RESULT score V H O scaled_bits、エラーなし。全件 H=1000、最終ターン O が予備台帳かつ実出力に一致、Vも一致。O<=T。scoreは正の10進整数で、scaled_bits は有限非負のf64。score=1+D(V−H)+round(scaled) を二進64→厳密有理数で別点検する（0.5は非負なので大きい方、丸め層へさらに浮動点を重ねない）。
3. v2の期待整数は旧捕捉記録/旧区間と候補Q20の整数・parsed/both包絡、または単色同点の構成。12件をその値と厳密比較、原入力SHAも左右で一致。合う見込みは旧→候補が 1→1、835868→498754、33281→32669、1→1、702912→420452、31521→30504。これは **この時点のモデル期待で、測定値でない**。ずれた行は旧・新どちらか、純色か、量/材料/丸めを区別し、期待値や包絡を観測後に書き換えない。
4. 境界の期待整数は dry 1、ghost_transfer 1、ghost_capped 1、mixed6_padded 241、half_padded 2、nonintegral_domain 1。前5の parsed scaled bit 区間を凍結検証器で照合。ghost2件の T40_VOL は厳密に 2^-51、SECOND_CMY は [RN(2^-51/20),1,0]。half は有理の整数目安3と解析済ファイルのbinary64期待2を区別し、両入力由来の包絡[2,3]なのでQ20認証の拒否は維持。nonintegral は公式規則上の合法期待、Q20整数証明の範囲外として旧保持を維持する。「ローカル公式点が取れた＝限定証明の範囲が広がった」ではない。
5. すべて合えば「このWindows/WSL等の固定した **配布ツールのネイティブビルド** における人工18の照合」。ブラウザでの実行、実ジャッジのバイナリ/浮動ルール・入力由来との等価性、本番の点や順位、候補採択はいずれも未判定。RC非零・明示WA・点の差・ghostビット差は別に分類し、一つも隠さない。
