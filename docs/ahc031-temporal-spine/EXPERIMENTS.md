# 再実行用の腕と版

全て candidate.cpp を基材にする。実験だけは次のプリプロセッサ設定も使う。保存した通常提出用の版には追加フラグ不要。元の候補は WIDTH REGIMES の incumbent.cpp に凍結。

| CSV | 予算 | 腕と定義 |
|:--|:--|:--|
| dev-mini | 670 ms | SPINE=0, TEMPLATE=0、TEMP_RESERVE=110。TIME_MODE 0/1/2/3。mini-label は2＋RELABEL=1 |
| dev-vertical | 670 ms | SPINE=0,TEMPLATE=0,TEMP_RESERVE=110、VERTICAL_MODE 1/2 と TIME_MODE 0 または2を比較 |
| dev-template | 670 ms | SPINE=0,TIME_MODE=0,TEMPLATE 1/2/3/4、既出・ピーク列・再帰分割・縦境界補間 |
| dev-column | 670 ms | SPINE=0,TIME_MODE=0,TEMPLATE=2 と COL 1/2、既出のみ・ピーク列ラベル |
| pilot-spine | 2,150 ms | TEMPLATE=0。spine=帯だけ、spinelab=帯＋日別面積再割当て、spinet=帯＋横壁軌道＋再割当て、pair=横壁軌道のみ |
| pilot-template | 2,150 ms | pure=テンプレート4のみ、cheap=テンプレート2のみ、hybrid=通常版、全て通常版と同じ上限 |
| pilot-anchor | 2,150 ms | experiments/fixed-anchors.patch を適用し、固定室を左に置く別実験。下にコマンド |
| *-anchor-diagnostic | 固定仕事量 | diagnostic_anchor.cpp。上記の別案が使える容量構成の仮説を測る。スコア測定ではない |
| held-a/b, stress, formal | 2,150 ms | 通常ビルドした candidate.cpp と incumbent.cpp |

定義名は AHC031_ を先頭に付ける。調査用標準エラーは AHC031_STATS と AHC031_TEMP_STATS で、通常版にはなし。

    # 別案の固定室を使う版。元のcandidate.cppは変更しない。
    patch -o /tmp/ahc031-anchor.cpp candidate.cpp < experiments/fixed-anchors.patch
    g++ -std=c++23 -DAHC031_SPINE=0 -DAHC031_TIME_MODE=0 -DAHC031_TEMPLATE=1 \
      -DAHC031_TEMPLATE_RESERVE=15 -DAHC031_STATS -DAHC031_TEMP_STATS \
      /tmp/ahc031-anchor.cpp -o /tmp/ahc031-anchor

    # 固定仕事量の診断。開発入力は reproduce.sh を held で実行すると生成される。
    g++ -std=c++23 bench_similarity.cpp -o /tmp/ahc031-fixed-work
    /tmp/ahc031-fixed-work /tmp/ahc031-held/dev/in/*.txt
    g++ -std=c++23 diagnostic_anchor.cpp -o /tmp/ahc031-anchor-diagnostic
    /tmp/ahc031-anchor-diagnostic /tmp/ahc031-held/dev/in/*.txt

絶対費用がタイのときも出力座標は一致するとは限らない。生成ケース・ソース・出力のハッシュを分け、壁時計実験は探索回数の再現を保証しない。初期のプール参照の初期化順による実装バグは修正してから再計測した。CSVは修正後の値だけ。
