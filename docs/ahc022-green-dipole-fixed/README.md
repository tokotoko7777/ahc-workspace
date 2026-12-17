# AHC022：トーラス上の温度差を、必要なところだけ維持する

**開発8図での固定配置診断。本番順位は未更新。** 現状の最高確認版は公式3,000件で489,622,993,592点・184位相当。本番首位Jirotechは2,808,216,532,758点。[同一採点の根拠](publication/OFFICIAL_EVIDENCE.md)。

配置費を最小化しながら出口間の識別に使う温度差を保つ。トーラスのラプラシアンの零空間は定数で、平均を除いたグリーン関数を使うと、1本の温度差の変更は2地点を正負の源にする場として書ける。複数の差をまとめると、同じ実セルが複数の出口から観測されることを使える。弱い70対では、単一の温度差に加え、すべてのオフセットの旧温度差方向への射影も守る。量子化・クリップ後に実際の観測上の弱点を確認する。連続緩和の厳密性を17色の整数盤には移さない。

新配置を考えるのに使った8ケースそのもので、**同じ観測方針**と、エネルギーを揃えた一律縮小腕と比較。全24件で公式Rustと独立整数採点が一致。

| 盤 | 絶対点 | 配置費 | 測定費 | 質問回数 | 誤答 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 184位版の元の盤 | 23,428,303 | 704,724,014 | 31,812,100 | 26,427 | 0 |
| 盤全体を同費用まで縮める | 27,173,241 | 615,427,034 | 37,917,600 | 31,455 | 0 |
| 差の制約を共有した新しい盤 | 27,347,121 | 615,836,902 | 35,345,400 | 29,350 | 0 |

元の盤には8勝、同費用一律には6勝2敗（+173,880点、最大改善除外でも+84,912、幾何平均比1.00525）。質問は同費用一律から2,105問減少。固定盤は同じバイナリの配置段階のあとに投入するので、新配置を作る時間は含まない。まだオンラインでのコストや未使用入力での誤答は不明。fixture対応は提出版ではなく、未知ケースでの盤を計算する機能を持たない。診断コードを採用版にしない。

## 固定配置の追試

[公式ツール](https://img.atcoder.jp/ahc022/u4u4grds7n.zip)のSHA-256は `d4bc4f50335717fe862a2d822c500fdb5d09addd638c5b3518e247ee660ff58d`。展開・ビルドして、このディレクトリの `official/tools/target/release/` に `gen` と `tester` がある状態にする。GNU C++23、Python 3。fixtureには公開座標と温度・オフセットだけが入っていて、本番データや隠れた正解は持たない。公式genで作るノイズ等はテスタと独立採点のみに渡す。

```bash
sha256sum -c FILES.sha256
(cd layout-diagnostic; ../official/tools/target/release/gen seeds.txt)
python3 make_green_fixtures.py
python3 build_fixed_grid22.py publication/candidate.cpp > layout-diagnostic/fixed-grid.cpp
g++ -std=gnu++23 -DAHC022_FIXED_GRID_REPLAY=1 layout-diagnostic/fixed-grid.cpp -o layout-diagnostic/fixed-grid
# 元の記録は保持し、新しい出力先を使う
mv layout-diagnostic/fixed-result.csv layout-diagnostic/fixed-result.saved.csv
python3 -B bench_fixed_grid22.py
```

`green-fixtures-*.json` は前処理版差分の凍結値で、盤の原本SHAと差分SHAを照合して展開する。浮動小数の同点を別実装で再生成すると盤が変わり得る。rawは `evidence/raw-fixed.tar.gz`、ケース別は [台帳](layout-diagnostic/fixed-result.csv)。
