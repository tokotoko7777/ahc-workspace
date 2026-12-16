# 再現
この研究は元のAHC017の14位相当に対する「同じ閉鎖集合の受け入れ日」を変える。過去本番の既存結論を上書きしない。元と同じGNU C++23・ソース内O3、外部ヘッダなし。シェルの追加フラグは対照実験の設定であって最適化フラグではない。

    g++ -std=gnu++23 frozen14.cpp -o /tmp/ahc017-14eq
    g++ -std=gnu++23 score_fast.cpp -o /tmp/ahc017-independent
    for name in frontier frontier_speed frontier_live frontier_reuse; do
      g++ -std=gnu++23 "test_$name.cpp" -o "/tmp/ahc017-test-$name"
      "/tmp/ahc017-test-$name"
    done

研究版は単一ファイルの engine-frontier-restart.cpp。FRONTIER_ARMS.txtの共通マクロと各腕を付けてコンパイル。例:

    mkdir -p /tmp/ahc017-replay-bin
    g++ -std=gnu++23 -DAHC017_DIAG=1 -DAHC017_SHARE=1 -DAHC017_SHARE_PATH=1 \
       -DAHC017_SHARE_PREFIX=1 -DAHC017_SHARE_ENDPOINTS=2 -DAHC017_PATH_REQUIRED=1 \
       -DAHC017_PATH_COMPACT=1 -DAHC017_SHARE_RATE=269 -DAHC017_PLATEAU=0 \
       -DAHC017_PATH_AGGREGATE=3 -DAHC017_NEUTRAL_SHADOW=0 -DAHC017_RECEIVER_UPPER=0 \
       -DAHC017_RECEIVER_EXACT=0 -DAHC017_FRONTIER=2 -DAHC017_FRONTIER_SPEED=0 \
       -DAHC017_FRONTIER_LIVE=1 -DAHC017_FRONTIER_POOL=1 \
       engine-frontier-restart.cpp -o /tmp/ahc017-replay-bin/frontier-union

- 同時間開発は固定マクロなし、固定仕事の再現は AHC017_FIXED_PROPOSALS=14000 とし名末尾に -fixed。
- 固定観測だけの engine-frontier-shadow.cpp は上の共通フラグを当て、AHC017_RECEIVER_EXACT=1、AHC017_FRONTIER=0,1,2,3,4,5,6。0が完全仮計算、4–6が各腕と完全計算の比照。
- engine-frontier-speed.cpp の SPEED 0/1/2/3 は原型/辺走査共有/畳み込み木/両方。研究版診断は固定14,000 + RECEIVER_EXACT=1 + FRONTIER=2 （双方の完全比較は5）。
- engine-frontier-pool.cpp の POOL 1/2/3 は道路ごとの2日候補の和集合/各閉鎖マスク2日/各マスク4日。固定部は FRONTIER=5, SPEED=3で全日比較も同時。全体CPUに全日検算を含むため、この腕の計測は探索部だけと区別する。
- engine-frontier-reuse.cpp と同じライブ構成に FRONTIER_REUSE=0,1,2,3 を追加。0=再利用なし、1=解放元の厳密値、2=受け入れの純閉鎖部分集合の厳密値、3=双方。候補の絞り込みの後に既知値を注入し、候補集合は同じ。
- engine-frontier-regret.cpp は初期解のみの比較なら BUILD_ONLY=1、WARM_REGRET=0/1/2。0は旧、1は次善との差、2は低リスクの日の少なさ優先。初期子はこの研究版候補と分離。
- 以前の強い再始動は元のengine-restarts.cppとrestarts-flags.txt。固定監視の基準2日はAstra自作の前回凍結未採用の提案法（開発ベンチだけ）であり、正式な最良と同じとはいわない。
 
公式のgen、vis、公開本番seedリスト（重複除外専用）を任意のディレクトリに用意し、必要なバイナリをすべて同じディレクトリへ。再実行:

    python3 replay_generated.py frontier-develop /tmp/ahc017-official \
      /tmp/ahc017-replay-bin /tmp/ahc017-frontier-replay --core 0 --scorers 1,2,3,4

公式ディレクトリは bin/gen, bin/vis, seeds.txt。各比較の腕の正確なファイル名・バイナリSHAはRESULT_INDEX.json。壁時間駆動はクロックの影響で出力SHAまで一致する保証はない。固定計測の出力一致と、能動比較で現実に変更した出力の合法性は分けて判定する。公式採点と独立全点対採点の値は常に二重照合。提出はしていない。
