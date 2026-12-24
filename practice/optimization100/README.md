# 最適化 120問　AHC の練習帳

**独自の10問を解く**　[111〜120 最適化実験室](LAB.md) · [アニメーション付きの問題文](112/README.md) · [再生と採点](lab.html)

[001 巡回セールスマン問題](001/README.md) で始め、[100 二人で回る巡回セールスマン](100/README.md) に戻ります。[短期AHC 実戦編](SPRINT.md) と [最適化実験室](LAB.md) を加え、全120問で67部品を使います。

- **経路の改善を試す**　[001](001/README.md) → [003](003/README.md) → [009](009/README.md) → [100](100/README.md)
- **ハンガリー法を使う**　[011 交換だけでは詰まる例](011/README.md) → [018 未割当を許す](018/README.md) → [090 定員を守りながら班分け](090/README.md)
- **AHC 向けの実装から入る**　[027 時空間 BFS](027/README.md) → [028 長い待機](028/README.md) → [081 焼きなまし](081/README.md) → [093 ビームの重複排除](093/README.md)

- **短期AHCの実装例を探す**　[実戦編10問の索引](SPRINT.md) → [101 集配](101/README.md) · [103 地図](103/README.md) · [110 配車](110/README.md)

## まず動かす

リポジトリ直下から、問題番号を変えて実行できます。各問の `solve.cpp` は [ライブラリ](../../library/README.md) を読み込みます。単体版を作りたい場合は、最後の行で展開します。

```sh
g++ -std=gnu++23 -O2 -I. practice/optimization100/001/solve.cpp -o /tmp/opt001
printf '5\n0 0\n4 0\n4 3\n0 3\n2 1\n' | /tmp/opt001
python3 scripts/bundle.py practice/optimization100/001/solve.cpp --source-ref HEAD -o /tmp/opt001.cpp
```

## 分類と検証

入力値は特記がなければ整数で、番号は0始まりです。厳密79問は最適値を求めます。近似40問は制約を満たした解の得点を競います。001だけは16都市以下で厳密、17都市以上で近似です。近似では一般に最適性を保証しません。069は最適半径の2倍以内です。

このディレクトリ（practice/optimization100）から Python 3.10 以上で実行できます。検証に使った環境は Python 3.12.16 と GCC 14.2.0 です。

```sh
python3 judge.py 001
python3 judge.py 001 --input 10
python3 judge.py 001 --exe ./tsp
python3 judge.py all -j 4
```

各問に固定12入力、合計1,440入力があります。総当たりや小さい参照解と照合し、配置や操作を出す問題は出力から得点を再計算します。入力は `tests/ch01.py` などで生成します。判定は空白区切りです。実行1回の待ち時間は10秒です。`--exe` は自分でビルドした実行ファイルを指定し、近似解が基準を下回っても値を表示します。標準解答の検査では基準以上の品質も確認します。

|比較した範囲|基準|改善|同点|悪化|
|---|---|---:|---:|---:|
|001の17・260・500都市|最近傍で作った巡回|3|0|0|
|081〜090|各解法で説明した初期配置|115|5|0|
|091〜099と100|幅1の貪欲解、100のみ番号順の2経路|69|51|0|

この比較では選択肢を増やした分だけ探索量も増えています。速度や未知の入力での強さを比べる実験ではありません。091〜100 の小規模な110入力では最適値を別計算し、110件とも一致しました。全入力の上限での実行時間は未測定です。題材は独自の練習用で、AtCoder の公式問題や順位とは関係ありません。

## 第1章　経路と巡回

巡回順を作り、挿入・反転・部分集合 DP で直す。

| 問題 | 分類 | 使用部品 | 解答 |
|---|---|---|---|
| [001　巡回セールスマン問題](001/README.md) | 併用 | `route-utils` · `route-window-dp` | [solve.cpp](001/solve.cpp) |
| [002　急ぎの立ち寄り先](002/README.md) | 厳密 | `route-utils` | [solve.cpp](002/solve.cpp) |
| [003　集荷してから配達](003/README.md) | 厳密 | `ordered-pair-insertion` | [solve.cpp](003/solve.cpp) |
| [004　順序指定のある校正作業](004/README.md) | 厳密 | `route-window-dp` | [solve.cpp](004/solve.cpp) |
| [005　2本の搬送列を合流](005/README.md) | 厳密 | `route-merge-dp` | [solve.cpp](005/solve.cpp) |
| [006　一方通行の寄り道修正](006/README.md) | 厳密 | `route-utils` | [solve.cpp](006/solve.cpp) |
| [007　特急券を使う区間](007/README.md) | 厳密 | `route-utils` | [solve.cpp](007/solve.cpp) |
| [008　運転手の最長担当距離](008/README.md) | 厳密 | `binary-search-answer` | [solve.cpp](008/solve.cpp) |
| [009　夜間だけの経路修復](009/README.md) | 厳密 | `route-window-dp` · `route-utils` | [solve.cpp](009/solve.cpp) |
| [010　入場料つきスタンプラリー](010/README.md) | 厳密 | `route-utils` · `best-keeper` | [solve.cpp](010/solve.cpp) |

## 第2章　割当とフロー

誰をどこに置くかを、費用・容量・相性で考える。

| 問題 | 分類 | 使用部品 | 解答 |
|---|---|---|---|
| [011　空いた席に誰を戻すか](011/README.md) | 厳密 | `hungarian` | [solve.cpp](011/solve.cpp) |
| [012　最後の救援車の到着](012/README.md) | 厳密 | `binary-search-answer` · `bipartite-matching` | [solve.cpp](012/solve.cpp) |
| [013　出店できない屋台](013/README.md) | 厳密 | `bipartite-matching` | [solve.cpp](013/solve.cpp) |
| [014　夜勤の外注費](014/README.md) | 厳密 | `min-cost-flow` | [solve.cpp](014/solve.cpp) |
| [015　採算の取れる研究計画](015/README.md) | 厳密 | `max-flow` | [solve.cpp](015/solve.cpp) |
| [016　展示の同時配置禁止](016/README.md) | 厳密 | `conflict-assignment` | [solve.cpp](016/solve.cpp) |
| [017　貸し出す撮影機材](017/README.md) | 厳密 | `bipartite-matching` | [solve.cpp](017/solve.cpp) |
| [018　断ってもよい案件](018/README.md) | 厳密 | `hungarian` | [solve.cpp](018/solve.cpp) |
| [019　電波塔の離隔](019/README.md) | 厳密 | `binary-search-answer` · `two-sat` | [solve.cpp](019/solve.cpp) |
| [020　合流する給水網](020/README.md) | 厳密 | `max-flow` | [solve.cpp](020/solve.cpp) |

## 第3章　最短路と時間

現在地だけで足りないときに、状態へ何を足すか考える。

| 問題 | 分類 | 使用部品 | 解答 |
|---|---|---|---|
| [021　往復できる観測基地](021/README.md) | 厳密 | `graph-bfs` | [solve.cpp](021/solve.cpp) |
| [022　特典を使える高速道路](022/README.md) | 厳密 | `dijkstra` | [solve.cpp](022/solve.cpp) |
| [023　標識を反転する回数](023/README.md) | 厳密 | `zero-one-bfs` | [solve.cpp](023/solve.cpp) |
| [024　避難所の最悪距離](024/README.md) | 厳密 | `multi-source-bfs` | [solve.cpp](024/solve.cpp) |
| [025　補助金のある輸送](025/README.md) | 厳密 | `bellman-ford` | [solve.cpp](025/solve.cpp) |
| [026　診療所を1か所建てる](026/README.md) | 厳密 | `floyd-warshall` | [solve.cpp](026/solve.cpp) |
| [027　一晩だけ開くゲート](027/README.md) | 厳密 | `space-time-bfs` | [solve.cpp](027/solve.cpp) |
| [028　工事中の連絡路](028/README.md) | 厳密 | `safe-interval-path` | [solve.cpp](028/solve.cpp) |
| [029　途中で鍵を拾う迷路](029/README.md) | 厳密 | `grid-bfs` | [solve.cpp](029/solve.cpp) |
| [030　経由地の訪問順も決める](030/README.md) | 厳密 | `graph-bfs` · `route-window-dp` | [solve.cpp](030/solve.cpp) |

## 第4章　木と連結性

つなぐ費用、切ってよい辺、先行する作業を調べる。

| 問題 | 分類 | 使用部品 | 解答 |
|---|---|---|---|
| [031　井戸と水道管](031/README.md) | 厳密 | `kruskal` | [solve.cpp](031/solve.cpp) |
| [032　通信出力の上限](032/README.md) | 厳密 | `dsu` | [solve.cpp](032/solve.cpp) |
| [033　三つの集落の集合地点](033/README.md) | 厳密 | `lowest-common-ancestor` | [solve.cpp](033/solve.cpp) |
| [034　片道で終える点検車](034/README.md) | 厳密 | `tree-diameter` | [solve.cpp](034/solve.cpp) |
| [035　閉鎖できる高額駅](035/README.md) | 厳密 | `lowlink` | [solve.cpp](035/solve.cpp) |
| [036　道路を1本だけ交換](036/README.md) | 厳密 | `lowlink` | [solve.cpp](036/solve.cpp) |
| [037　無制限の作業班](037/README.md) | 厳密 | `topological-sort` | [solve.cpp](037/solve.cpp) |
| [038　一方通行の宝探し](038/README.md) | 厳密 | `strongly-connected-components` | [solve.cpp](038/solve.cpp) |
| [039　時計のずれ幅](039/README.md) | 厳密 | `weighted-dsu` | [solve.cpp](039/solve.cpp) |
| [040　ループ前の観光](040/README.md) | 厳密 | `functional-graph` | [solve.cpp](040/solve.cpp) |

## 第5章　区間と盤面

区間や長方形の集計を、何度も走査せずに求める。

| 問題 | 分類 | 使用部品 | 解答 |
|---|---|---|---|
| [041　屋外ステージの場所](041/README.md) | 厳密 | `cumulative-sum-2d` | [solve.cpp](041/solve.cpp) |
| [042　正方形の湿地保全区](042/README.md) | 厳密 | `cumulative-sum-2d` · `binary-search-answer` | [solve.cpp](042/solve.cpp) |
| [043　広告を1枚取り外す](043/README.md) | 厳密 | `difference-array-2d` · `cumulative-sum-2d` | [solve.cpp](043/solve.cpp) |
| [044　井戸を囲む長方形](044/README.md) | 厳密 | `largest-empty-rectangle` | [solve.cpp](044/solve.cpp) |
| [045　消火栓の候補を比較](045/README.md) | 厳密 | `grid-flood64` | [solve.cpp](045/solve.cpp) |
| [046　閉館中の最長メンテナンス](046/README.md) | 厳密 | `interval-union` | [solve.cpp](046/solve.cpp) |
| [047　最も静かな録音枠](047/README.md) | 厳密 | `sliding-window-minimum` | [solve.cpp](047/solve.cpp) |
| [048　回線増強を取り消す](048/README.md) | 厳密 | `range-add-range-maximum` · `difference-array` | [solve.cpp](048/solve.cpp) |
| [049　最短の募金期間](049/README.md) | 厳密 | `cumulative-sum` | [solve.cpp](049/solve.cpp) |
| [050　二つの倉庫への仕分け](050/README.md) | 厳密 | `fenwick-tree` · `binary-search-answer` | [solve.cpp](050/solve.cpp) |

## 第6章　列と文字列

いままでの列のどの情報を残せば、次の判断ができるか考える。

| 問題 | 分類 | 使用部品 | 解答 |
|---|---|---|---|
| [051　高度記録の打ち切り](051/README.md) | 厳密 | `longest-increasing-subsequence` | [solve.cpp](051/solve.cpp) |
| [052　展示列を指定順へ](052/README.md) | 厳密 | `inversion-count` | [solve.cpp](052/solve.cpp) |
| [053　短い案内テープ](053/README.md) | 厳密 | `sequence-overlap` · `route-window-dp` | [solve.cpp](053/solve.cpp) |
| [054　繰り返し模様の原版](054/README.md) | 厳密 | `prefix-function` | [solve.cpp](054/solve.cpp) |
| [055　鏡文字の修復](055/README.md) | 厳密 | `manacher` | [solve.cpp](055/solve.cpp) |
| [056　印章を2度押せる長さ](056/README.md) | 厳密 | `z-algorithm` | [solve.cpp](056/solve.cpp) |
| [057　切り取る広告語](057/README.md) | 厳密 | `aho-corasick` | [solve.cpp](057/solve.cpp) |
| [058　照明パネルの得点](058/README.md) | 厳密 | `xor-basis` | [solve.cpp](058/solve.cpp) |
| [059　立ち寄れる幅のある足場](059/README.md) | 厳密 | `segment-tree` | [solve.cpp](059/solve.cpp) |
| [060　規格を統一できる区間](060/README.md) | 厳密 | `sparse-table` | [solve.cpp](060/solve.cpp) |

## 第7章　幾何と施設配置

候補を減らして、距離・面積・監視範囲を最適化する。

| 問題 | 分類 | 使用部品 | 解答 |
|---|---|---|---|
| [061　最も遠い観測塔](061/README.md) | 厳密 | `point-2d` · `convex-hull` | [solve.cpp](061/solve.cpp) |
| [062　三角形の展示広場](062/README.md) | 厳密 | `point-2d` · `convex-hull` | [solve.cpp](062/solve.cpp) |
| [063　壁を抜ける配線](063/README.md) | 厳密 | `point-2d` · `segment-intersection` | [solve.cpp](063/solve.cpp) |
| [064　全員が使える作業区画](064/README.md) | 厳密 | `axis-aligned-rectangle` | [solve.cpp](064/solve.cpp) |
| [065　直線上の中継局](065/README.md) | 厳密 | `binary-search-answer` | [solve.cpp](065/solve.cpp) |
| [066　移動相談所の開設費](066/README.md) | 厳密 | `coordinate-compression` · `fenwick-tree` | [solve.cpp](066/solve.cpp) |
| [067　海岸線からの電波](067/README.md) | 厳密 | `integer-square-root` | [solve.cpp](067/solve.cpp) |
| [068　倉庫を一つ選ぶ](068/README.md) | 厳密 | `point-2d` · `top-k` | [solve.cpp](068/solve.cpp) |
| [069　救急拠点の最悪距離](069/README.md) | 近似 | `farthest-point-sampling` · `point-2d` | [solve.cpp](069/solve.cpp) |
| [070　少数のセンサー](070/README.md) | 厳密 | `coverage-counter` | [solve.cpp](070/solve.cpp) |

## 第8章　日程と資源配分

容量や締切を守り、限られた手数で報酬を得る。

| 問題 | 分類 | 使用部品 | 解答 |
|---|---|---|---|
| [071　遠征のかばん](071/README.md) | 厳密 | `chmin-chmax` | [solve.cpp](071/solve.cpp) |
| [072　会場を貸し出す](072/README.md) | 厳密 | `coordinate-compression` | [solve.cpp](072/solve.cpp) |
| [073　締切までの一日仕事](073/README.md) | 厳密 | `dsu` | [solve.cpp](073/solve.cpp) |
| [074　二隻に積み分ける](074/README.md) | 厳密 | `binary-search-answer` | [solve.cpp](074/solve.cpp) |
| [075　隣同士で束ねる](075/README.md) | 厳密 | `cumulative-sum` | [solve.cpp](075/solve.cpp) |
| [076　増設する生産ライン](076/README.md) | 厳密 | `binary-search-answer` | [solve.cpp](076/solve.cpp) |
| [077　長距離トラックの給油](077/README.md) | 厳密 | `sliding-window-minimum` | [solve.cpp](077/solve.cpp) |
| [078　検査順の優先度](078/README.md) | 厳密 | `cumulative-sum` | [solve.cpp](078/solve.cpp) |
| [079　空振りする探査機](079/README.md) | 厳密 | `probability-move-dp` | [solve.cpp](079/solve.cpp) |
| [080　一文字だけ直す操作列](080/README.md) | 厳密 | `forward-backward-dp` | [solve.cpp](080/solve.cpp) |

## 第9章　局所探索と再割当

合法な配置を作り、差分評価と焼きなましで直す。最後は割当を厳密に解き直す。

| 問題 | 分類 | 使用部品 | 解答 |
|---|---|---|---|
| [081　二班に分ける](081/README.md) | 近似 | `edge-swap-delta` · `simulated-annealing` · `best-keeper` | [solve.cpp](081/solve.cpp) |
| [082　干渉を断つ周波数](082/README.md) | 近似 | `edge-batch-delta` · `simulated-annealing` · `best-keeper` | [solve.cpp](082/solve.cpp) |
| [083　基板の一列配置](083/README.md) | 近似 | `edge-swap-delta` · `simulated-annealing` · `best-keeper` | [solve.cpp](083/solve.cpp) |
| [084　試験日の衝突と希望](084/README.md) | 近似 | `edge-batch-delta` · `simulated-annealing` · `best-keeper` | [solve.cpp](084/solve.cpp) |
| [085　巡回販売の拠点選び](085/README.md) | 近似 | `point-2d` · `simulated-annealing` · `best-keeper` | [solve.cpp](085/solve.cpp) |
| [086　広告費を引いた到達価値](086/README.md) | 近似 | `coverage-counter` · `simulated-annealing` · `best-keeper` | [solve.cpp](086/solve.cpp) |
| [087　並列機械の残業](087/README.md) | 近似 | `simulated-annealing` · `best-keeper` | [solve.cpp](087/solve.cpp) |
| [088　納期の遅れを抑える](088/README.md) | 近似 | `simulated-annealing` · `best-keeper` | [solve.cpp](088/solve.cpp) |
| [089　揺れの小さい積み替え](089/README.md) | 近似 | `cumulative-sum` · `simulated-annealing` · `best-keeper` | [solve.cpp](089/solve.cpp) |
| [090　定員ぴったりの配達班](090/README.md) | 近似 | `hungarian` · `point-2d` | [solve.cpp](090/solve.cpp) |

## 第10章　ビームと総合演習

途中の状態を絞りながら最後まで作る。最終問では巡回と担当の両方を改善する。

| 問題 | 分類 | 使用部品 | 解答 |
|---|---|---|---|
| [091　両端からの競り](091/README.md) | 厳密 | `simple-beam-search` | [solve.cpp](091/solve.cpp) |
| [092　電池で動く撮影台](092/README.md) | 近似 | `simple-beam-search` | [solve.cpp](092/solve.cpp) |
| [093　拾った宝石は一度だけ](093/README.md) | 近似 | `simple-beam-search` | [solve.cpp](093/solve.cpp) |
| [094　工房への再投資](094/README.md) | 近似 | `simple-beam-search` | [solve.cpp](094/solve.cpp) |
| [095　曲順で変わる拍手](095/README.md) | 近似 | `simple-beam-search` | [solve.cpp](095/solve.cpp) |
| [096　棚をまたぐ箱](096/README.md) | 近似 | `simple-beam-search` | [solve.cpp](096/solve.cpp) |
| [097　回転盤を止める時刻](097/README.md) | 近似 | `simple-beam-search` | [solve.cpp](097/solve.cpp) |
| [098　模様を織る](098/README.md) | 近似 | `simple-beam-search` · `aho-corasick` | [solve.cpp](098/solve.cpp) |
| [099　畑ごとの休耕日](099/README.md) | 近似 | `simple-beam-search` | [solve.cpp](099/solve.cpp) |
| [100　二人で回る巡回セールスマン](100/README.md) | 近似 | `route-utils` · `route-window-dp` · `point-2d` | [solve.cpp](100/solve.cpp) |

## 第11章　短期AHC 実戦編

[どこを借りるか・検証結果](SPRINT.md)

| 問題 | 実装で使う工夫 | 解答 | 参考にした公式問題 |
|---|---|---|---|
| [101 遅配と積載上限のある宅配便](101/README.md) | 時間窓と積載を守るペア挿入 | [solve.cpp](101/solve.cpp) | [AHC006](https://atcoder.jp/contests/ahc006/tasks/ahc006_a) |
| [102 通信が途切れる鍵付き迷路](102/README.md) | 鍵の有無を含む前向き・後ろ向き DP | [solve.cpp](102/solve.cpp) | [AHC009](https://atcoder.jp/contests/ahc009/tasks/ahc009_a) |
| [103 隣接関係を残す学区再編](103/README.md) | 境界辺の本数と連結性を別々に管理 | [solve.cpp](103/solve.cpp) | [AHC024](https://atcoder.jp/contests/ahc024/tasks/ahc024_a) |
| [104 二段取りできる倉庫クレーン](104/README.md) | 退避をまとめて1手にするビーム | [solve.cpp](104/solve.cpp) | [AHC026](https://atcoder.jp/contests/ahc026/tasks/ahc026_a) |
| [105 重複キーのある速記盤](105/README.md) | 順番は焼きなまし、場所は DP で復元 | [solve.cpp](105/solve.cpp) | [AHC028](https://atcoder.jp/contests/ahc028/tasks/ahc028_a) |
| [106 回転スタンプで色を合わせる](106/README.md) | 古い影響を消してから新しい差分を足す | [solve.cpp](106/solve.cpp) | [AHC032](https://atcoder.jp/contests/ahc032/tasks/ahc032_a) |
| [107 残土輸送の配車と空車回送](107/README.md) | 最小費用流の輸送量を有向経路に変換 | [solve.cpp](107/solve.cpp) | [AHC034](https://atcoder.jp/contests/ahc034/tasks/ahc034_a) |
| [108 壊れ物を守るスライド仕分け](108/README.md) | 幅外の完成解も保存するビーム | [solve.cpp](108/solve.cpp) | [AHC042](https://atcoder.jp/contests/ahc042/tasks/ahc042_a) |
| [109 当番表を生む引き継ぎ規則](109/README.md) | 近傍ごとの成果を測って選択率を調整 | [solve.cpp](109/solve.cpp) | [AHC044](https://atcoder.jp/contests/ahc044/tasks/ahc044_a) |
| [110 交差する搬送ロボットの配車](110/README.md) | 仮割当と予約付き時空間 BFS を分離 | [solve.cpp](110/solve.cpp) | [AHC046](https://atcoder.jp/contests/ahc046/tasks/ahc046_a) |

## 第12章　最適化実験室

[再生方法と探索量の比較](LAB.md)

| 問題 | 何を決める？ | 実装の見どころ |
|---|---|---|
| [111 二色の影絵工房](111/README.md) | ガラスの列と表裏 | [2本の投影を同時に差分更新](111/solve.cpp) |
| [112 夜光虫の波紋](112/README.md) | 毎晩の栄養の注ぎ先 | [同時発火を解決して1層進める](112/solve.cpp) |
| [113 化石標本の鑑定台](113/README.md) | 検査木の形と分岐条件 | [検査費を引いて葉を分割する](113/solve.cpp) |
| [114 蓄電島の潮車](114/README.md) | 全車の開始位相と回転方向 | [周期の位相を選び、蓄電を時系列で評価](114/solve.cpp) |
| [115 天文台の最後の乾板](115/README.md) | 毎夜の天体と現像の時機 | [未現像の価値を順位に加える](115/solve.cpp) |
| [116 風待ちモビール](116/README.md) | 部品の組み合わせと左右 | [部分木を交換して組立順の制約を守る](116/solve.cpp) |
| [117 うわさの満ちる前に](117/README.md) | 誰にいつ訂正を届けるか | [競合する二陣営を同期更新する](117/solve.cpp) |
| [118 交互に開く活字箱](118/README.md) | 辞書の二分と印刷手順 | [辞書を外で探索し、内側の DP で組版を復元](118/solve.cpp) |
| [119 雲母を切り出す二枚刃](119/README.md) | 総面積を守る左右の切り口 | [残り面積の上下界でビームを枝刈り](119/solve.cpp) |
| [120 鉱物館の封印入札](120/README.md) | 全相場に共通の入札額 | [落札の境目だけで頑健な入札を探す](120/solve.cpp) |

基本100問の部品の出典は [ahc-workspace](https://github.com/tokotoko7777/ahc-workspace/tree/c82cba1bcf0801844701b77c621ab2b5af2ea8dc/library) にあります。
