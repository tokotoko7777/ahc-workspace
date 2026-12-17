# AHC048由来の3D Morton最近傍：計時前の人工固定比較

**今回の範囲**：人工バイト列13本の作成とPythonの独立読戻し、旧コードの無変更抜出し、C++ベンチソースと反転順の準備のみ。コンパイル、C++試験、時計性能、自然・公式入力、元解答・正式結果・Gitの変更は未実施。ここから速度は主張しない。実行は別承認の後。このベンチは**正式AHC048の入出力・得点・解答全体**を測るものではない。

## 1. 完全一致を時間より先に

- テープに保持するもの：順序付き整数3D点と32bit順位、順序付きwarm元添字、順序付き問い合わせ。同じ点・順位・warmを索引腕に渡す。距離は量子化前の正確な二乗ユークリッド。人工では全軸0〜1,600,000に固定し、距離の最大は7,680,000,000,000。旧signed64・新Checked64・新FullInt32で同じ値域に収まる。
- q16の6本は人工の原色15/17/20色で支持≤3の全配合と当時と同じ列挙順、当時のpacked rankを持つ。人工の問い合わせは整数原色域から16倍。同じ純色warmはテープの最初のK点を原色順に使う。旧nativeは原色からその場で計算するが、C++ verifyでwarm座標/順位・台帳の点列/順位・旧native/tapeの全散布点列・base/shiftを一致させる。新nativeも同じ原色から全配合を再作成し、生成済み点を使う腕とは分ける。
- 小Nの7本は自由人工点。こちらは旧nativeでなく、旧核へ既製点を渡す最小adapterで対照。4つ以下の先頭点を同じ順でwarm。N34/35には外点2を置き、同じ非一点葉内で32→33点になる対を入れる。密葉、ほぼ共線、原色がすべて同一点の確認も分ける。
- 全13入力では順位は一意で旧の番兵UINT32_MAXを使わない。距離同点は順位順、ゆえに旧が返す順位から元添字は一意。新ではさらに元添字（ペイロード参照）と距離も確認。旧にない同順位・全int32端・中断の一般挙動は別の単体試験に残し、この分母に混ぜない。
- Pythonの独立readbackは全ファイル・各sectionのSHA256、入力の共通範囲、小Nの狙い、q16の全順位・配合列・warmを別の組合せ生成で検算済み。C++ verifyはさらに全7,792問合せについて、符号付き128bitによる独立全走査で逐次照合する。旧nativeは返した点と順位を比較（距離は点から一意）、他は距離・ordinalが返る腕でそれも比較。RSS/時間差はverifyで測らない。**1件でもずれ、失敗、欠落したら計時に進めない**。hex digestは計時の腕の取り違え検知で、完全一致の代用ではない。digest違い、欠落、timeoutも分母に残す。

## 2. 腕と計測範囲

|対照|旧または基準|新または分離|測定範囲|
|---|---|---|---|
|native-live（主）|正式105由来の無変更CountedGridとWatch。旧の原色→配合→索引、raw問い合わせ→距離→Recipe|原色→同配合列を作る→Checked64索引、raw query→16倍→Recipe。新の配合列生成も256刻みの時計チェック|旧固有の融合処理込み。ファイルI/O、配管、配合の選び方、旧ソルバの他部分は対象外|
|tape-live|旧の最小adapter、物理Clock pollあり|同じ既製Entry、Checked64、物理Clock pollあり|配合生成とraw/query換算を除いた索引の構築・検索（warm含む）|
|tape-off|旧Watch.live=false。元のカウントは残る|新Checked64、コンパイル時NoStop|診断とNoStopの差も含む。ここだけで純演算が速いとは言わない|
|width-off|Checked64 no-stop|FullInt32 no-stop|同一点・範囲・版で距離の型幅だけを変える|
|flat-small／flat-native|点を所有する線形ループ、同点順位を厳守|Checked64 no-stop|小Nで構築費込みの選択の強い対照。線形は全部見るのでwarmを二度走査しない（warm点も点列にある）。大Nは同じ1巡のみ|

native-live/tape-liveは期限を1時間先に置き、それより短い外側上限をかける。実Clockを読んでも期限で処理量が変わらない。両実装の実APIポーリング差を含み、同poll回数ではない。新nativeの一時ベクタ確保/埋め/破棄は構築へ含める。新だけ準備済みの値を使って旧nativeと比較しない。Checked64の性能を、既定FullInt32へそのまま転写しない。

- **Build**：常駐テープから新規索引を完成させる区間。1回未計時暖機後、各腕16回（q16）／48回（小N）、同数fresh construct。旧の配合生成、warm、新indexの一時領域は含む。first answer検算、各回の破棄、stdoutは別。破棄の壁/CPUは別列（buildに足さない）。allocator通常再利用の条件で、cold-startではない。外部1プロセス1腕。
- **Query**：索引構築＋同じ向きの1回の全問合を暖機し、測定は完成索引でテープを固定回数だけ全探索。q16は24周、小N192周、N1024は48周、N8192は16周。flat-nativeのみ両腕同じ1周。問い合わせ、順、warm、返答を軽く消費する負担を共通化（1passごとのdigest）。読み込み、構築、暖機、出力を含めない。GNUコンパイラのmemory barrierで反復の定数化を防ぐ。定常運転でありcold-cacheではない。
- **Memory**：別プロセスでinput-only、fresh、replace（旧索引を保ったまま次が完成）をKiBで保存。最初のロード後・1回目構築＋1問後・replace後のru_maxrssは高水位であり時点RSSではない。共通Tapeには型の違うChecked64/Full向けEntryの両コピー（各16Nの想定）＋パース時の順位リストがあるので、差は索引の実割当そのものではない。small Nでもdense固定領域（37,449 Node、32,768 Leaf、典型サイズ32/20なら約1.77MiB）がある。旧は16Nの散布点と構築一時レコード・bin、reserve由来のBox余裕。新は16Nの散布点＋4N順位sidecar、16Wのwarmコピー、一時bin、正確なBox数。atomic rebuildのピークには両世代と構築scratch。RSSだけで分解できなければ別プローブで確保量を数える（時計腕に混ぜない）。

## 3. 同条件反転と事前判定

- 今回はコマンド台帳まで。承認後、元資産/人工SHAを照合。同じGNU g++23、CPU、フラグ。O3はソース内。旧Kernelはbyte同一（元solverはビルドしない）。CPUを使うC++の固定比較・計時は、共用排他FDを実取得しCPU6固定、他の重いジョブを止めた状態で。固定verifyの許可だけで時計/RSSは動かさない。ホスト・コンパイラ・core id・affinity・SHA・完走/失敗/外側上限を記録。1プロセス外側45秒、強制終了待ち2秒案。総壁枠は親の後続判断。正式順位や別研究の排他が必要なら、1ペアを分割せずブロック間で明け渡す。
- 同じテープのペアを連続実行し、A→B/forward、B→A/reverse、B→A/forward、A→B/reverseで4ブロック。逆順ブロックではテープ順も反転。buildでも両順2回ずつ。buildの生ns、queryの総nsと問数を壁/CPU双方で保存、同テープのpaired比と中央値、全rawを保存。途中成績で腕やseed・回数を変えない。反復は同じ人工データへの測定であり独立ケースではない。
- 速度の最初の主張範囲は「この人工q16通常形状のネイティブ索引」。通常3本（K15 cloud、K17 corners、K20 cloud）の1 build＋1,000問合せの壁時の和で新が旧より3%以上小さい、各通常テープのpaired中央値は非悪化、CPU和も同方向、stress3本（slim/hot/same）の各中央値は悪化10%以内、4ブロックすべて取得、を満たした時のみこの限定主張。算式：各ブロックでbuild時間の中央値＋query総時間/24、各テープ・腕の4ブロック中央値から和を作る。pairedは同ブロック新/旧比の中央値。build単体・query単体・破棄・RSSは別表。通常・stress・小Nを混ぜた単一倍率は出さない。比較の対象は本番性能/TL余裕/採用/順位ではない。
- 失速時：既製点のChecked64 vs Wide、Live vs off、nativeとtapeでの原色生成/materialize差、build vs query、密葉/同一点/小Nを順に切り分ける。旧vs新の差だけでsidecarや箱rank、tile走査のどれが原因かは断定しない。必要なら同点・ordinal保持を壊さない単一因子の別腕。小Nでflatが勝つことも結果であり、後から最良パターンだけを出さない。

## 4. 再現手順（C++の実行は別承認後）

人工の再生成・読戻し・台帳生成は無時計：

    sha256sum -c SHA256SUMS
    python3 -B generate_tapes.py /tmp/ahc-morton-tapes-new
    python3 -B verify_tapes.py /tmp/ahc-morton-tapes-new > /tmp/ahc-morton-tapes-readback.json
    cmp SYNTHETIC_READBACK.json /tmp/ahc-morton-tapes-readback.json
    cmp tapes/manifest.json /tmp/ahc-morton-tapes-new/manifest.json
    python3 -B plan_benchmark.py tapes/manifest.json > /tmp/ahc-morton-run-plan.json

後続のC++正しさだけの試験（共用FD保持、CPU固定のシェル内）：

    g++ -std=gnu++23 -Wall -Wextra -Werror bench_morton_3d.cpp -o bench_morton_3d
    mkdir -p exact-logs
    for f in tapes/*.m3t; do
        tag=$(basename "$f" .m3t)
        timeout -k 2s 45s ./bench_morton_3d verify "$f" > "exact-logs/$tag.stdout" 2> "exact-logs/$tag.stderr" || exit 1
    done
    python3 -B plan_benchmark.py tapes/manifest.json --verified exact-logs > bound-plan.json

bound-planはverify合格のfirst/forward/reverse digestを各腕へ渡す。各ファイルのSHA、stderr、退出状態も別検査。1失敗でも昇格させない。以下は各測定の追加承認後に使う形式（台帳生成スクリプトは起動しない）：

    ./bench_morton_3d build tape arm repetitions first_hex
    ./bench_morton_3d query tape arm passes forward_or_reverse pass_hex
    ./bench_morton_3d memory tape arm fresh_or_replace first_hex
    ./bench_morton_3d input-only tape

build出力: repetition、build_wall_ns、build_cpu_ns、drop_wall_ns、drop_cpu_ns。query: passes、exact_query_count、wall_ns、cpu_ns。memory: input_peak_KiB、first_peak_KiB、final_peak_KiB。

## 5. ソース来歴

- `include/q16-legacy-original.inc` は自作AHC048 `q16_counted_morton.inc`（SHA 9b85b31dfb108eb810ccf65c944aad5e60ed1fbbded9633c3d2ae32123e344c7）の完全コピー。`q16_morton_single.cpp`（SHA 5e6da34106940d384d7e842bc53292d83b7e6a250a0ea1da3a67a82aec6437d4）の既存定義部分だけをprefixにした。どちらも自作記録からの読出し。`extract_legacy.py` で厳密照合して再抽出。
- `include/q16-legacy-precomputed.inc` はadapter生成物。点・warmの取り込みとentryの表面型だけ差し替え、Morton cell/leaf/tile/BBox/分岐/距離/順位は同じ。min/maxだけ全点で求めるため旧nativeとの差は存在する。新とのindex-only対照用。
- `library/morton-nearest-3d.hpp` は先に単体確認した新候補とbyte同一（SHA dbff92fc6d54c3975f267f1e4d58db57158cffdaa38908ff3d99a383df96d88d）。元正式105版とライブラリ本体は変えない。
