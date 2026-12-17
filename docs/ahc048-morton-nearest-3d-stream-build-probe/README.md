# M/S/F stream-build probe: C++23 静的凍結

準備時点ではC++を**未コンパイル・未実行**。性能時計、公式/自然、既存の人工テープ、正式ソルバ、既存library/main、Gitは触っていない。元Vはコピーした未変更ヘッダから別の対照として呼び、旧nativeのベンチは変更/実行しない。下のC++コマンドは親へ知らせ共有の排他とCPU枠の承認を得るまで実行しない。

## ファイルと独立性

- `morton-feed-probe.hpp`: `ahc_feed_probe`研究用名前空間。5bit / 32点tile、rank sidecar、AABBのtie、探索、prefix/scatter/tile/mergeを先に凍結したMorton版から機械的に移植。生成入口と監査だけ別。既存ヘッダをinclude順で差し替えないようinclude guardも異なる。公開APIやC++17対応は変更しない。
- `feed-build-fragment.inc`、`port_feed_header.py`: workerを手で複製編集しない再生成手段。`pinned/unchanged-morton-nearest-3d.hpp` は元Vとバイト同一（SHA `dbff92fc6d54c3975f267f1e4d58db57158cffdaa38908ff3d99a383df96d88d`）。`feed_probe_fixed.cpp` は別コンパイル単位、`--fixed-qa-only`だけ。時計や速度モードは無い。
- 設計根は `../morton-nearest-3d-stream-build-design/STREAM_BUILD_DESIGN.md`（SHA `42421c5c731ae2de5c25d49d4ccd8ba1f5ce81768036f7df8688caf69bb27ba3`）。実装はM/S/Fのみ。AHC048の既存分岐や正式版は不変。

## 実装契約

- **M** は同数確保のvectorへ全Entryをpush、共通countがその配列を読む。**S** は同じ型幅の未初期化内部tmpへ全Entryを書いてから同count。**F** は同じtmpの次要素に書き、そのEntryを即count。M/S/F共通の幾何・点数・rank sidecar・bin・warm・末尾、同じ順で構築配列を確保する。M/Sは生成→countの順を保った対照、S/Fはtmpの配置・型を保った融合の対照。元V/native比較とは別。Mに第二の点配列は無く、Fにもscatter用のtmpは残る。
- 三腕とも提示された正確なbboxを使う。q16のtoyでは各純色が含まれ重みが非負・総和16なので、3軸min/maxを独立した純色計算で証明して渡す。probeは偽の箱を信頼せず、順序/metric範囲→点ごとの箱内確認→safeなwide差分→count→**全N点の実shadow走査**を全腕で行う。余分に広い箱もshadow値が異なれば拒否する。bboxを前計算したことで全走査を省略する腕は無い。
- 発生器は同一スレッドの同期offerを順に呼ぶ。戻りfalse（領域/個数/中断/確保）はsticky。emitの失敗を無視したり後で例外を投げても先の状態を消さない。false完了・通常exceptionはproducer failure、成功完了でN未満ならtoo few、N超過は書き込む前に拒否。producer内のbad_allocはallocation failure。ordinalはoffer順で自動割当。rankの最大値も有効でsentinelはordinal側だけ。warmの重複・順も共通。発生器/監査/停止callbackの再入や保持、他スレッドとの並行利用は対象外。
- 確保失敗を含め、scratchの初期化・吐出・検証・scatter・warm・タイルが終わってからpublish直前のpollと一度のswapだけで公開。元成功Data、旧payload/ordinalとqueryは失敗で不変。256仕事でのポーリング位相ラベルは融合で偏り得るため、C++ QAは各境界、逐次の途中、融合を含む全腕の**実offer中STOP**を分ける。停止ラベル頻度を性能結果とは呼ばない。
- 固定TUは型付きnoexcept監査で格納順、count順、全shadow順、scatterの元順と最終slotを読む。`NoAudit`はコンパイル時に記録なし。Queryは元の分岐のまま。監査は結果を直さず、時計なし。距離を符号付き128bitの総当り、配合を独立した色組選択＋組成の切れ目列挙、セル+slotを独立の整数除算と(cell, ordinal)全ソートで照合。全同点でも疑似payloadをordinalで引いたものまで一致させる。

## 固定人工QAの事前分母（未実行）

|対象|期待|
|---|---|
|人工形状|17（q16幾何4、全点同一座標と複数セルの同点、warm重複、密葉1/31/32/33/64/65/99、Checked64の片端/両端、FullInt32の片端/両端）|
|距離・rank・ordinal・点/payload|M/S/F/未変更V 各392問、同じ独立全走査|
|順・セル・slot|2,269点×4位相×3腕=27,228レコード。S/Mは全格納・後で全count、Fでは交互。位相ごとのordinalと点列・最終slotは同じ|
|不正入力/発生器の失敗|13種×3=39。空/ordinal上限/提示箱範囲/暖機点/過不足/狭すぎ・広すぎの箱/点域/発生器false・通常例外・bad_allocとsticky|
|中断|境界11×3、shadow中3、逐次の点生成/count中4、全モードのoffer中3、計43。成功旧を保持|
|確保失敗|各腕8＝24。共通array・非空tile、Mはvector単体確保、S/Fはtmpの故障。旧を保持|
|実行後の原子性|毎失敗で既存2点の同じ5問と照合し、最後に正しい代替を公開できることも検査|

結果が上記と異なる場合は通過としない。ソースを静的に見直しただけで、コンパイラ出力・成功ログは未作成。時計や実データのモードはこのTUに存在しない。

## 別承認後の再現形式（未実行）

静的な復元/監査（コンパイラ不要）：

    sha256sum -c SHA256SUMS
    python3 -B port_feed_header.py pinned/unchanged-morton-nearest-3d.hpp feed-build-fragment.inc morton-feed-probe.hpp
    python3 -B static_source_check.py

実際の固定QAは親へ承認と枠を求め、共有排他を実取得・CPU6、外部壁上限付きの新しいrawフォルダで行う。以下の64秒/32秒は実測値でなく将来の外側保護案であり、C++の時計は読まない。

    PREP=/path/to/this/stage
    RAW=/path/to/approved/new/logdir
    # RAW must exist and be empty. Hold shared CPU lock before either command.
    exec 9<>/workspace/shared/ahc-matched-benchmark.lock
    flock -nx 9 || exit 1
    cd "$PREP"
    taskset -c 6 timeout -k 2s 64s g++ -std=gnu++23 -Wall -Wextra -Werror feed_probe_fixed.cpp -o "$RAW/qa" >"$RAW/compile.stdout" 2>"$RAW/compile.stderr" || exit 1
    taskset -c 6 timeout -k 2s 32s "$RAW/qa" --fixed-qa-only >"$RAW/test.stdout" 2>"$RAW/test.stderr" || exit 1
    flock -u 9

所有権や構築の計時は固定の正しさを通した後、別の指示で。NoAuditの構造比較を計るTUはまだ未作成。既存のtape/nativeの結果を読み替えない。
