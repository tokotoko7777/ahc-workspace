# 実験腕の再現

full.patch / joint.patch / deck.patch はそれぞれ共通の incumbent.cpp から作る。speed.patch は凍結済み candidate.cpp に当てる。既定を上書きしない例：

    patch -s -o ../deck.cpp incumbent.cpp experiments/deck.patch
    g++ -std=gnu++23 -DAHC030_POSTERIOR=1 -DAHC030_WORLD_JOIN=1 -DAHC030_NOISY_WEIGHTED=1 ../deck.cpp -o ../deck

- dev.csv：全直積をそのまま列挙できる時だけ新版に入る full。POSTERIOR=1で有効、POSTERIOR_VALUE=0は残費用比較を無効にした情報量の対照。
- refined-dev.csv / pilot.csv：jointでWORLD_JOIN=1は結合1回8ms、2は隔ターン15ms。NOISY_WEIGHTED=1のdeck版は、少数配置で応答ごとの重み付き掘削・回答決定木を計算。確率質量が約98.7%以上ある上位最大9配置に限った試験で、真候補の集合は一切削らない。実行時間の割に別開発では改善しなかったため不採用。
- speed.csv：speed版に POSTERIOR_STATS=1 を指定。SITE_CACHEの有無による固定仕事の比較。末尾の診断列はマスク試行数、入力配置評価数、マスク内の油量和を評価したナノ秒。時刻が影響して操作が変わったケースを除き、同じマスク数・配置数・操作ハッシュで比較。全ケースの固定仕事一致を主張しない。
- 各定数の正しい接頭辞は AHC030_。手順は reproduce.sh。重み付き決定木の単体テストは test-deck.cpp の隣に作ったdeck.cppを置いてコンパイル。公開パックに実行ファイルや他人の解法を含めない。
