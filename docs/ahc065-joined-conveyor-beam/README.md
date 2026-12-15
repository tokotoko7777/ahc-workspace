# AHC065: 横400マスの搬送と、搬出境界をまたぐビーム

凍結候補。未使用24件・同じ240msで、短帯の無作為探索 98,203 → **75,872手**（−22.74%）。候補と全く同じ形の無作為探索からも 83,855 → **75,872手**（−9.52%、24勝）。単一ファイルの通常ビルド、公式の絶対得点、ケース別明細、再現手順を以下に保存した。正式本番150ケースは公開入手できず、首位比較は **未判定**。

## 出発点と、変えたこと

- [main 9fb8153](https://github.com/tokotoko7777/ahc-workspace/tree/9fb81532ac1f2092309b1e2887756e6c590c4d/problems/ahc065) は `.gitkeep` のみ。関連枝は [crossing-belts 37f1f97](https://github.com/tokotoko7777/ahc-workspace/tree/37f1f97176dcc631de043411873fa74d279b9a1a/problems/ahc065) と [joint-delivery-lookahead f531373](https://github.com/tokotoko7777/ahc-workspace/tree/f531373eb2eaaee30443e6c6df6296f5a83da40a/problems/ahc065)。関連PRの検索は該当なし。後者が今回の凍結旧版。以前の「第一箱の候補を8→4本に減らし、各候補で次箱を1本だけ仮搬出する」方式は未使用28件で手数 +6.30%、不採用。
- 旧版は横2行帯と縦2列帯の交差。各箱の最短8経路から、次の8箱の距離和が小さいものを選ぶ。今回は、全候補で400箱を毎回回転する代わりに、操作が各セルをどこへ移すかを前計算し、先頭12箱の座標だけを正確に動かす。上位の候補だけ全盤面を再生する。
- 1箱を搬出するたびに最良1本に潰さず、複数の盤面を保持した。累積の実操作数と後続箱が遠くならない評価で選別し、次の搬出を全候補から続ける。先頭12箱が同配置なら同じ層では重複を抑える。ただし、それより遠い箱は異なり得るので、全状態の同値性は主張しない。
- 一部の枝では、目標箱に触れず後続箱の距離を減らす準備回転を、各搬出区間の入口で一度だけ許した。準備も操作数に加算する。開発16件の旧形・240msで、無作為候補追加65,966手→境界ビームだけ64,497手（14勝2敗）→準備を含むポートフォリオ63,059手（16勝）。前の二箱仮再生とは、次箱以降の盤面をその場で捨てずに走らせ続ける点が異なる。

## 設営を変える

横方向の20行を幅2ずつに分けると1回の水平回転は40マスにしか届かない。400セルを1本の横蛇行にすれば、縦側を高速な4列帯へ残したまま、1回の横回転に次の箱を乗せられる候補が増える。左右の蛇行を別に作って、境界の列9・10の上端にある並行縦辺を2本の横辺に交換すると、1本の横蛇行に結合しながら中央付近に縦の戻り線も作れる。この形状を採用候補に固定した。どの形でも各セルの所属は横・縦の過不足ない2本で、移動距離は実際のベルト端点でBFSし直す。

固定ビーム（幅8・12候補）で16件。次の距離合計は全400セルから出口への単純距離で、**全箱の排出に要る操作数の下界ではない**、設営比較用の診断値。

| 設営 | 距離合計 | 16件の総手数 |
|---|---:|---:|
| 元の短帯 (0) | 5,800 | 66,766 |
| 横を全盤面蛇行、縦は2列帯 (4) | 5,800 | 59,554 |
| 横を全盤面蛇行、縦は4列帯 (9) | 5,804 | 54,630 |
| 左右を上端で結合 (11) | 5,800 | **53,668** |
| 左右を中段で結合 (12) | 7,528 | 68,903 |
| 左右の結合なし (15) | 5,800 | 56,875 |

上端結合は単純距離がほぼ同じでも、横一手の副作用と合流位置が変わって改善した。中段での結合は逆に悪化。縦の全盤面化 (5/6/8) は単純距離合計9,220〜10,348となり、試した16件すべてで共通初期解を更新できず棄却。当初の鏡映 (10)、縦帯境界の移動 (13/14) は固定予算で旧形には勝ったが、上端結合より悪いので止めた。

## 採用を判定した結果

| 腕 | 開発240ms 16・手数↓ | 未使用240ms 24・手数↓ | 未使用24・得点↑ |
|---|---:|---:|---:|
| 元の旧版・固定8本 | 79,647 | 119,420 | 127,901,035 |
| 短帯の同時間無作為探索 (arm 0) | 65,521 | 98,203 | 134,669,745 |
| 短帯の搬出境界ビーム (arm 3) | 63,044 | 93,988 | 136,189,434 |
| 横全盤面蛇行＋縦4列帯のビーム (arm 7) | 52,059 | 78,257 | 142,532,348 |
| 上端結合・同時間無作為探索 (arm 11) | 55,856* | 83,855 | 140,138,999 |
| **上端結合・搬出境界ビーム (arm 10)** | **50,492** | **75,872** | **143,604,809** |

*開発で直接測った無作為対照は、横全盤面と上端結合を両方試す arm 9。採否用の別シードでは候補と同じ上端結合にそろえた arm 11 を使った。両レイアウトを試すビーム arm 8 は開発で arm 10 と同点、簡潔な arm 10 を凍結。

### 速度の切り分け

- 未使用24件の固定8経路では、旧版と射影版は **出力まで全件同一**。プロセス込み中央値は22.241ms→5.819ms（約3.82倍）。
- 長いベルトの実盤面再生では、同じコンベアに続けて入れた操作を内部でだけ (k) マス分の回転に置換。目標箱に初めて出口に達した時点で区間が終わるので、その間に別の箱が取り除かれることはなく、実盤面の合成は元の出力と厳密に等しい。同固定ビーム・同配置16件で出力ハッシュと54,630手が全件一致し、中央値66.647ms→50.597ms（約1.32倍）。
- 16種類の合法な配置で全盤面対照と63,360回の単回転・576回の搬出マクロを照合。符号付き大回転を1手ずつに分解した対照も一致。汎用部品案の散在回転を独立の12,000件で検証した。

### 通常ビルドと公式配布ケース

- 別の未使用12件・通常GNU C++23単一ファイル（内部予算1,740ms）: 固定旧版60,282手、同時間の短帯48,306手、同形状無作為41,091手、候補 **37,095手**（同形状比 −9.72%、12勝）。公式得点は順に63,784,940／67,617,792／70,417,517／**72,189,244**。候補の最大wallは **1.752065秒**。旧版とのソースSHAは [凍結メモ](ACCEPTANCE.md)。
- 公式ツール配布100ケース・同240ms: 旧版497,007手・533,083,907点 → 同時間短帯409,548手・560,996,494点 → 候補 **317,081手・597,922,156点**。同時間100勝。得点の対照差は36,925,662点。これは公式配布入力の得点であり、正式150ケースと混ぜない。
- 開発の比較、速度検証、未使用、配布を合わせて1,108出力すべて合法・完全搬出。公式Rustと独立Python採点が毎出力で一致。腕を交互起動してそれぞれ同一CPU上で逐次測定し、プロセス起動を含め、採点時間は除いた。

## 再現手順

Pythonは標準ライブラリのみ。GNU C++23単体パスに追加ヘッダや最適化オプションは不要。測定スクリプトのCPU 7・8が使えない環境では `--cpu` で指定する。時計打ち切り腕の出力はマシン負荷で変わる。

```sh
curl -L https://img.atcoder.jp/ahc065/b8iUCXAV.zip -o tools.zip
unzip -q tools.zip -d official
(cd official/tools && cargo build --locked --release --bin gen --bin vis)
bin=official/tools/target/release
for g in dev blind full; do "$bin/gen" "$g.seeds" --dir "$g"; done

g++ -std=c++23 candidate.cpp -o candidate
g++ -std=c++23 baseline_single.cpp -o baseline_single
g++ -std=c++23 -DAHC065_FIXED=1 candidate.cpp -o common_final
g++ -std=c++23 -DAHC065_ARM=0 candidate.cpp -o full0
g++ -std=c++23 -DAHC065_ARM=11 candidate.cpp -o full11
for a in 0 3 7 10 11; do
  g++ -std=c++23 -DAHC065_MS=240 -DAHC065_ARM=$a candidate.cpp -o blind$a
done
python3 verify.py "$bin/vis" blind blind.seeds replay_blind.csv ./baseline_single ./common_final ./blind0 ./blind3 ./blind7 ./blind10 ./blind11
python3 verify.py "$bin/vis" full full.seeds replay_full.csv ./baseline_single ./full0 ./full11 ./candidate
python3 verify.py "$bin/vis" official/tools/in distributed.seeds replay_distribution.csv ./baseline_single ./blind0 ./blind10 --cpu 8
python3 summarize.py replay_blind.csv replay_full.csv replay_distribution.csv

g++ -std=c++23 project_test.cpp -o project_test && ./project_test
g++ -std=c++23 layout_distance.cpp -o layout_distance && ./layout_distance
g++ -std=c++23 library-proposal/test.cpp -o library_test && ./library_test
g++ -std=c++23 -DAHC065_ARM=1 -DAHC065_FIXED=8 -DAHC065_PROFILE=9 candidate_pre_batch.cpp -o geom9
g++ -std=c++23 -DAHC065_ARM=1 -DAHC065_FIXED=8 -DAHC065_PROFILE=9 candidate.cpp -o geom9_batch
python3 verify.py "$bin/vis" dev dev.seeds speed_replay.csv ./geom9 ./geom9_batch
```

開発時の版も残した。 `candidate_v1.cpp` が短帯だけの初回腕、`candidate_geometry_v1.cpp` が前半形状0–9、`candidate_pre_batch.cpp` が形状0–15・一手ずつ回転版、`candidate_bdev.cpp` が内部まとめ回転を採用した開発版。固定形状診断は `-DAHC065_ARM=1 -DAHC065_FIXED=8 -DAHC065_PROFILE=N`、そのまま240msの開発試験は `-DAHC065_ARM=N -DAHC065_MS=240` を指定。

[ケース別明細](case-results/)には入力・出力ハッシュ、公式点、操作数、計時がある。[正式証跡](OFFICIAL_EVIDENCE.md)／[ライブラリ案](LIBRARY_FEEDBACK.md)／[次回の具体案](NEXT_EXPERIMENT.md) も参照。
