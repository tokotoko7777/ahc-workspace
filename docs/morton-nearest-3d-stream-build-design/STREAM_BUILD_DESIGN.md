# Morton 3D 構築：配合生成をcountと同じループへ入れる（設計段階）

**範囲**：静的設計と独立した小さい人工モデルだけ。C++ヘッダ・索引・旧105版・benchmark stage/台帳・Gitを変更しない。配合q値/試験段/実ケースを切り替えず、新しい公式・公開データ、本番、時計、RSS、コンパイルは行わない。これは性能の証拠でも統合許可でもない。

## 背景と仮説

親の固定台帳に基づく結果：生成込みnative-liveの通常3本では1 build＋1,000問が79.247→88.999ms（+12.31%、不採用）。同じ既製点を入力したtape-liveは96/96で、通常3本の構築は旧47.599→新46.374ms（−2.57%）、query 16.605→14.348ms（−13.59%）。native/tape間は別窓で、旧におけるbbox由来も異なるため、時間差を中間vectorのコストと断定しない。示唆は「生成した点を索引のcountへ渡す入口を改善する価値がある」であり、同じ既製点の索引を全面変更する根拠ではない。

現在の新nativeは配合を一度だけ列挙し、`vector<Entry>` を埋めて、`rebuild` のbbox全走査、count、scatterへ渡す。旧nativeは同じ配合を一度だけ列挙しながら仮レコードに書いてcountし、後でscatter。この違いを踏まえ、新でも生成のたびに内部tmpへ格納してcountする。作業用tmpは、格子のprefixを決めて安定散布するため残る。**中間vectorのレイヤを消すが、全点一時保持をゼロにするわけではない**。現自作Entryと同じ幅を維持する第一歩では、保持バイトが必ず減るわけでもない。仮説は全Entryを一度メモリから読み直すループと、一時点→countの入口の機能重複を減らすこと。

## 凍結した第一対照（実装未着手）

|腕|生成・格納とcount|境界確認|測定で問えること|
|---|---|---|---|
|V：既存の強対照|元の新native、vectorを渡す|元の全走査|原点の品質と入出力。またVの時計採否は従来どおり保護|
|S：逐次・scan影|生成を共通内部tmpに全部格納→同じtmpを順番に読みcount|Fと同じ証明箱、count前の点ごとのガード、実際に全N件を再走査する影|融合をしていない強い一因子対照。余分なvector・tmpコピーなし|
|F：融合・scan影|生成したEntryを同じtmpの次スロットへ格納→そのEntryを直ちにcount|Sと完全同じ|同じ作業域で生成の直後にcountできる効果。S/F以外を因果比較に使わない|

S/Fとも同じサイズの`Entry[n]`を使い、同じ割当回数と初期化、安定散布、rank sidecar、warm、末端のtile/merge、query境界（native raw→Q倍→Recipe）を維持。毎点生成・tmp書込・count各1回、shadow boundsの全走査各1回。Sの保持に不必要な余計コピーを足さず、呼び出し元に両方のvectorを持たせない。S/F比較で切り分けるのは入口の読み直し・局所性・ループ融合であって、配合生成自体の計算量を省くことでも、点サイズやrank配置の変更でもない。元Vとの差にはbbox供給と影を行う時点も含まれるので、V/Fだけで一因子と呼ばない。

## certified bboxは共通前提、削除は別因子

`q=16`、各行の配合係数は非負で総和16、純色16の点を各原色について実際に列挙する。任意の軸で全点が原色の最小×16と最大×16の間に入り、両端は純色で達する。したがって原色3軸×Kだけで**同じ正確な**外接箱を供給できる（重複・全同座標も同じ）。certifierには既存q16 enumeratorと同じ原色束・点順・N formula・metricを結びつける。C++でデータを借りたまま外側から可変にしない。元の汎用`rebuild`や正式版には手を加えない。任意のストリームに無検査bboxを受け取る公開APIにしない。

- `lo<=hi`を各軸で検査し、q16の範囲0..1,600,000、Checked64の範囲、N/size_t/uint32の表現可能性とwarmを先に確認。元のq16 paletteの0..100,000範囲・正の係数/総数16も守る。S/F同様、各Entryに対し **セル計算前** に座標・証明箱内・正しい型を検査。`int64_t(x)-int64_t(lo)` のように先に拡げ、狭い整数で差を作らない。幅`w=bit_width(hi-lo)`、shift`max(0,w-5)`なら各成分0..31、Mortonセル0..32,767。箱が狭すぎればbinへ触れる前に失敗。吹き出た一点を後続shadowで検出すればよいという設計ではない。
- Emitterが自前の順位とは別に付与するordinalは常に0..N−1の昇順。`seen==N`の直後の出力を拒み、完走時にはNと一致を確認する。各カウントの前にそのordinalのrankをsidecarへ初期化し、箱最小の比較は既にcountしたsourceに限定する。rankはuint32の全域を許し、順位重複でも同距離時の順序は`(distance²,rank,ordinal)`。warm原本の最初Kのordinal（一般試験では重複・任意順）を同じ源から参照し、ペイロードはordinalとともに守る。rankをordinal代りにしない。配合順が違うだけで見かけのtieを動かさない。
- **影はS/Fとも実際に全N件の座標を再読しmin/maxを計算**、正確な純色箱と一致しない限り完成にしない。安全な大きめ箱でも葉配置・速度条件を動かすので拒否。影を置く位置は両腕で同じcount直後、prefix/scatter前。元Vはcount前に全走査するため、その順序差をS/Fの効果に含めない。
- 将来bbox因子の別試験をするときは、SまたはFの**片方を固定**し、「同じbbox＋影有り」と「同じbbox＋影無し」で分ける（count前各点ガードを落とさない）。既知bboxの計算だけ比較したいなら、別に同じN走査とポーリングを残しmin/max演算だけを分ける。いまはどちらも起動しない。

## 実装の最小境界と中断

提案だけ：別研究用`morton-feed-probe.hpp`と別`feed_probe.cpp`。元の`library/morton-nearest-3d.hpp`・C++実験本体は無修正。将来の操作境界は下記だけであり、別のgrid/build pipelineを書き直さない。

    auto next = pending_scratch(n, certified_hull, warm);  // 元Dataは不変
    if (mode == SeparateShadow) {
        producer([&](Entry e) { validate_then_put(next, std::move(e)); });
        require_exact_count(next);
        for (Ordinal i = 0; i < n; ++i) count_with_existing_cell_box_and_rank(next, i);
    } else {
        producer([&](Entry e) {
            const Ordinal i = validate_then_put(next, std::move(e));
            count_with_existing_cell_box_and_rank(next, i);
        });
        require_exact_count(next);
    }
    require_full_shadow_bounds_scan(next, certified_hull);
    original_prefix_and_stable_scatter_warm_tiles_merge(next);
    poll_before_publish();
    publish_only_by_swap(next);  // 以後失敗を返さない

- 期限は既存の協調停止の意味を維持。入口/確保/境界のpoll、一定の論理仕事カウント（生成1、count1、shadow1、以後同一）を揃える。S/Fでイベント順は変わるので、同数の時計読取概略とblock長を保ちつつ、stop粒度の差を別検査。ただ早くするためのpoll間引きはしない。発行の途中切断、count直後、影中、scatter/merge、publish直前の模擬停止に耐える。測定する版で観測のために余分な計数を両腕の一方だけへ足さない。
- `invalid_bounds/out_of_range/too_many/too_few/invalid_warm/producer_failure/stopped/alloc_failure` の扱いを明確に区別。例外または途中停止は新しいscratchだけを解放し、既存の公開索引・ペイロード・queryはそのまま。末尾のポーリングが中断を返すならswapしない。空集合の一般仕様などは既存公開実装で保ち、このq16実験ではN>0の範囲のみ扱う。
- 既存VとS/Fの初回は時計より先。人工の出力を再生し、全点と元ordinal・warm、セル順・箱とtie、全queryの整数距離とペイロード、元Vへの比較、範囲・大小の壊れた箱・番兵衝突と中断/確保失敗を独立照合。同一点/混合rank/密葉の検証も要る。未完または同一でない腕は次へ進めない。問題ならSの余分な仕事がないか、aliasで配合列を壊していないかを先に調べる。人工データ追加やC++の起動、元の6ケースの別実験、それ以外は別承認。

## 今回済ませた人工モデル

`stream_count_toy.py` は実装候補ではないPythonの最小モデル。両腕の入口・影走査・安定scatter・tieとペイロード・swapする場所を独立した整数全走査で照合。15人工例を各262問合せ、両腕の失敗20、各イベントを狙った途中停止56、確保故障8で旧インデックスを保持。生成純色の箱と実配合の箱、q16の全同点/順位最大値、Checked64/Full int32の端、狭い/広い箱、異常個数、STOP/publish、warmのordinalや非合法producerを含む。実際のC++箱や速度、採点器とは別。C++の中断/例外検証はこれで通ったと見なさない。

    sha256sum -c SHA256SUMS
    python3 -B stream_count_toy.py

保存のため実行したのはこのtoyだけ。計時なし。

## 追加規約：vector有りの影と、現行nativeへの主張を分離

別の **M（materialized-vector / shadow）** を、将来の構築計時の必須対照として設計にだけ追加する。Mは現行の`std::vector<Entry>`の`reserve(N) + push_back`で全配合を1回保持してからcountする。S/Fと同じ証明済みbbox、同じ点ごとの範囲ガード、同じ位置・件数の**実N点shadow min/max走査**、同じcount/scatter/warm/tileとnative query境界を使う。vector自体が共通scatter入力で、Mにも第二の点配列や余計なコピーを足さない。MとSは同じ順序で必要な確保/解放と境界pollを置く。C++で所有/解放の境界をそろえられない部分があれば計時前に明文化し、純粋なcontainer効果と呼ばない。

- **M↔S**：両方「全量生成→count」。配合順やcountを変えず、別のvector所有/入口を内部scratchへ置き換える差を分ける。一時点を持つバイト数が減るとは限らない。
- **S↔F**：内部tmp・bbox/影とも同じで、生成とcountの融合だけ。M↔Fの差を全部vectorや全部融合へ割り当てない。M自身も静的設計止まりで今回のtoy実測とは区別。
- **「現行nativeより速い」**：影付きM/S/Fのいずれかが速いだけでは不可。元の生成込み現行Vはbbox走査の位置や実APIが違い、Vを変えず同じ窓・同じ仕事・同じ時間区間でも比較する。旧AHC048との性能主張には旧nativeも同期して残す。最初は人工の正確性、速度はその後の別承認。これまでの旧native対Vの不通過は維持し、V/M/S/Fを異なる窓の中央値から差し引いて因果分解しない。
