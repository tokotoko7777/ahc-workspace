# 汎用部品案：辺が減るだけなら、今の辞書順最短経路を再利用する

AHC054の暫定地図では未知のマスを空きと仮定し、壁を見つけた時だけ経路が消える。既に選んだ最短経路の残りが全て通れるなら、競合経路は新しく現れず、短くならず、同点順位も上がらない。目的地が変わる・残り経路のマスが塞がる場合にだけBFSをやり直す。

[ヘッダ](library/monotone-shortest-route.hpp) / [短い例](examples/monotone_shortest_route.cpp) / [テスト](tests/monotone_shortest_route_test.cpp)。固定の隣接順を持つ無重み無向グラフ向け。ブロックは単調増加で、再開放や辺追加はresetと元のブロック情報の再登録が必要。ランダム1,200グラフ・288,000問い合わせを前向きBFSに照合し、キャッシュ再利用74,994、再構築131,783。候補の分岐先を変えたりブロックした現在地を渡したりしても、毎回の前向きBFS結果と一致。

    g++ -std=gnu++23 tests/monotone_shortest_route_test.cpp -o route-test
    ./route-test
    g++ -std=gnu++23 examples/monotone_shortest_route.cpp -o example
    ./example

AHC054用のパディング盤面特化版は [route.inc](evidence/route.inc)。同一盤面18×32乱順の完全再生576と途中再開1,728。実動・潜在目標・乱順カーソル・初視認を照合し、BFS展開98,815,187→66,434,758（−32.77%）。同上限28件を専有CPUで交替して測った別の試験では、経路キャッシュ有無で全出力一致、テスター込み時間のペア幾何平均0.89449倍。一般ヘッダの時間倍率とは別。これは部品の提案で、今回のスコア候補の正式採用やmainへの変更とは独立。
