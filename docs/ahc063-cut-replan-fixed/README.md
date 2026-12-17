# AHC063: 切断で落とした餌を、旧接尾辞なしで使う

**固定仕事の研究のみ。マクロ不採用、正式の順位相当は更新なし**。既存の本番同一2,000件 **1,528,231,254,924（274位相当）**、首位 rhoo 1,985,281,373,098（共通1,267人で再集計）。[既存正式版](https://github.com/tokotoko7777/ahc-workspace/tree/research/ahc-playbook/docs/ahc063-inventory-locked-suffix) / [公式問題と採点](https://atcoder.jp/contests/ahc063/tasks/ahc063_a)。本番入力は開いていない。

## 区別しているもの

旧の `planned_sheds` は早い誤色付近まで切ってから、基本は1餌ずつビームで新しく延ばす。以前に試した逆回収は同じ盤面・頭に戻して**元の接尾辞**を提案として与えたため、身体差で切断時期がしばしば変わった。今回、最近の食事場面から同じ合法な短い切断を列挙し、元の接尾辞を一切使わず終盤を最初から構築した。

1. 普通の再探索は切断後、1個ずつ次の餌を探す。初期値として既存の出力も保持。
2. 向き指定は、落とした連続の餌列をどちらの端から何個取るかを一括で選ぶ。
3. 挟み込みは、連続の餌列を途中でやめ、元からあった別の餌を1つ食べて、残りの列に空いている方から入り直す。途中で誤色が増える手も後段が回収するなら捨てない。盤面・餌・長さの原状回復は要求しない。
4. 新規状態対照では、より強い通常探索が生成した全状態を「頭からの全身体順・全色順・盤面全餌」の**完全一致**と最短時刻で保存。発進状態を絞り、通常探索で全く生成されなかったか、もっと早く達したマクロ状態だけから後段を伸ばす。状態生成の違いと、単に同じ状態を余計に計算したに過ぎない場合を分ける。ハッシュのみで同一と扱わない。

対象は既に開発に使った公式genの自然12、高密度8（N16/M176/C7）。先の同時間計測の強い旧出力を本研究の固定出発点にした。全腕で合法切断266を共用。切断なし腕は同じ旧の時点から切らずに再探索し、分岐順と仕事の上限は強い通常腕と同じ。ただし出せる候補が少なく、実際に展開した数は異なる。**壁時間を等しくした結果でも、独立採否でもない。**

## 全120出力が公式Rustと独立再生で一致

| 固定腕 | 費用 | 手 | 誤色 | 欠け | 旧より勝/同 |
|---|---:|---:|---:|---:|---:|
| 元の強い旧を固定 | 5,467,633 | 7,633 | 408 | 69 | 0/20 |
| 切断＋普通 | 5,377,702 | 7,702 | 403 | 67 | 5/15 |
| 切断＋向き指定 | 5,417,687 | 7,687 | 409 | 66 | 5/15 |
| 切断＋元の餌を挟む | 5,407,666 | 7,666 | 408 | 66 | 5/15 |
| 切断＋普通強化 | 5,367,716 | 7,716 | 402 | 67 | 7/13 |
| 切断なし＋普通強化 | 5,437,633 | 7,633 | 409 | 67 | 2/18 |
| 通常到達を除外した挟み込み | 5,407,711 | 7,711 | 406 | 67 | 5/15 |

切断後に新しく組み立てる通常強化は切断なし比−69,917、6勝12同2敗、最大改善を除くと−39,916。ただし通常強化の経路探索展開は1,378,821対737,497で、同仕事・同時間の因果判定ではない。高密度だけでは通常切断強化が2勝5同1敗、最大改善を除くと+10,008悪化。切断後の探索自体も既存技能に近く、この場で採用しない。

マクロは通常強化の到達状態になかった発進候補を3,871回（266切断中230で1つ以上）作った。3,431は元の餌を途中で挟んでおり、通常と同じか遅い状態1,673とは分けて数えた。新規状態から441回の続行を行ったが、通常強化に対し+39,995、1勝13同6敗、最大改善除外で+40,014。唯一の対通常勝ちは自然0007で19手だけ短縮。通常版より余計な展開をしても目的値に結びつかなかった。新規到達性と得点の両方を追う必要があった。候補生成差は身体順・色順・餌盤面の複合差であり、3,871を一意な食事順の個数とは解釈しない。

## 再現

GNU C++23（コードにO3 pragma）、Python3.9以上、公式Rustの `vis`。時刻比較には使わず、固定展開上限を使う。

```bash
sha256sum -c SHA256SUMS
mkdir -p bin run official/unpacked
curl -fsSL https://img.atcoder.jp/ahc063/EbfTtMTp.zip -o official/tools.zip
echo '1e33aa4e7fa4b6e08eac2b1dafb4e33ca8205fe2891809bd4264ed9abc4adaf0  official/tools.zip' | sha256sum -c
unzip -q official/tools.zip -d official/unpacked
(cd official/unpacked/tools && cargo build --release --bin gen --bin vis)
tar -xzf results/artefacts.tar.gz -C run
g++ -std=c++23 src/pocket.cpp -o bin/pocket
g++ -std=c++23 src/pocket2.cpp -o bin/pocket2
python3 src/verify_pocket.py
python3 src/pocket.py run/timed20 run/re-run-pocket run/time_natural run/time_dense
python3 src/pocket2.py run/timed20 run/re-run-pocket-controls run/time_natural run/time_dense
```

単体ファイルの研究版（引数に旧出力と腕を渡す）:
```bash
{ printf '#define AHC063_TEST\n#include <bits/stdc++.h>\n'; cat src/incumbent.cpp src/reverse3.inc; sed -e '/^#define AHC063_TEST$/d' -e '/^#include "/d' src/pocket2.cpp; } > run/pocket-single.cpp
g++ -std=c++23 run/pocket-single.cpp -o bin/pocket-single
bin/pocket-single run/timed20/time_natural.0007.old.out novel_bridge < run/time_natural/in/0007.txt > run/pocket-single.out
cmp run/pocket-single.out run/pocket_controls20/time_natural.0007.novel_bridge.out
```

将来戻る場合は、回収順のマクロを膨らませるのではなく、未回収色を見て早い段階の構築に反映するか、強い通常の切断再探索を先に同時間・新規入力で検証する。旧窓延長は再試行しない。
