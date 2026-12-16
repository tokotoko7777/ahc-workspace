# 再現
GNU C++23、各単一ソースにGCCのO3、外部最適化・追加ヘッダ不要。旧最良は frozen14.cpp。正式比較の出典は OFFICIAL_EVIDENCE.md。
 
    g++ -std=gnu++23 frozen14.cpp -o /tmp/ahc017-14eq
    g++ -std=gnu++23 score_fast.cpp -o /tmp/ahc017-independent
    for k in scaffold_bound deep_fallback deep_capacity counterfactual; do
      g++ -std=gnu++23 "test_$k.cpp" -o "/tmp/ahc017-test-$k"
      "/tmp/ahc017-test-$k"
    done
 
- 初期のみ：AHC017_BUILD_ONLY=1。frontier-scaffold-init では engine-scaffold-parent-v0.cpp に WARM_SCAFFOLD=0/1/2/3。診断の重み和を現在の本体では64bitに拡張したが、計測した36件は audit_scaffold_diagnostic.py が全木をPython整数で再構成し、実最大760,287,819で旧32bitも安全と確認。
- 木の閉路追加：engine-scaffold-spanner.cpp に WARM_SCAFFOLD=2 と SCAFFOLD_SPANNER=0/1/2。最短木、交通重み付き距離を基準に保護した短い閉路、重複の多い道路をやや除く短い閉路。完全割当失敗なら旧初期解に戻る。
- 同じ整形・同じ時間：engine-deep-warm.cpp に DEEP_ARMS.txt のフラグ。各腕共通で DIAG=1 FRONTIER_LIVE=0 RECEIVER_EXACT=0 NEUTRAL_SHADOW=0 RECEIVER_UPPER=0。SHAはRESULT_INDEX.json。
- 初期解だけの neutral prefix: 同じ engine-deep-warm.cpp, BUILD_ONLY=1 WARM_SCAFFOLD=2 SCAFFOLD_SPANNER=1、制約を付け直す腕は SCAFFOLD_PREFIX=1/2（2はさらに予約数を少なくできる）。出力が同じなら係数効果を主張しない。
- もう一つの初期構築：engine-counterfactual.cpp, BUILD_ONLY=1 DIAG=1 COUNTERFACTUAL=0/1/2。0は旧の子部分木近似、1は全辺を対象に清浄グラフでの単独閉鎖の正確値、2は高優先の冒頭だけ。
 
公式gen/visと公式の公開seed（生成重複除外だけに用いる）を別dirへ。binariesは RESULT_INDEX.json に名前付き。
 
    python3 replay_generated.py deep-full-develop /tmp/ahc017-official \
        /tmp/ahc017-replay-bin /tmp/ahc017-deep-results --core 0 --scorers 1,2,3,4
 
公式dirの配置は bin/gen, bin/vis, seeds.txt。壁時間駆動ではCPUによりケースの出力SHAが当時と異なり得るが、保存した計測のハッシュは別アーカイブから復元できる。公式値・本番順位・局所代理目的を混同しない。
 
counterfullの7腕: 旧 = deep-old、強再始動 = deep-restart、旧+750ms = share-old-extra。単独閉鎖順の候補は engine-counterfactual.cpp にGNU C++23と DIAG=1/FRONTIER_LIVE=0/RECEIVER_EXACT=0/NEUTRAL_SHADOW=0/RECEIVER_UPPER=0、COUNTERFACTUAL=1または2、WARM_RESTARTS=0または2を付ける。counterfixedはこれに FIXED_PROPOSALS=14000 を足し同じ提案件数。各腕のビルド時の実績SHAはRESULT_INDEX.json。
 
ゼロ枝の反復: engine-zero-warm.cpp の BUILD_ONLY=1、WARM_ZEROFAST=0/1/2（2は各根の旧パッチが本当に空とassert）、DIAG=1。最初に deep-zero-init を公式＋独立採点する。zero_fixed_repeats.py . 6 CORE は採点済みのハッシュに全144結果が一致するかを見ながら、CPUを交替で繰返し測る。
