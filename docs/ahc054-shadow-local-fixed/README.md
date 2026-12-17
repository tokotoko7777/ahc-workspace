# 強い影から始める2マス閉路交換（固定仕事）

弱い旧を出発点とする最初の閉路交換は、同上限で増量した旧より弱かった。今回は強い影を先に固定し、**その盤面の開閉を2マスだけ入れ換える**。公式新規の通常6、ストレス6。各ケースで旧の影盤面、同数の葉交換、閉路交換の平均／平均＋下位25%平均／変更後の真距離の下界だけで絞る腕を分けた。

| ケース | 強い影 | 葉交換 | 閉路平均 | 閉路尾部 | 真距離下界 |
|:--|--:|--:|--:|--:|--:|
| 通常6 | 31,524 | 31,814 | 36,984 | **36,732** | 31,524 |
| ストレス6 | 38,243 | 38,245 | 39,471 | **39,113** | 38,243 |

尾部は通常+16.52%（5勝1分0敗）、ストレス+2.28%（3勝1分2敗、最大−84手・−3.05%）。最大改善1件を除いた差も+3,184／+336。変更後に実際の視認が同じであった接頭辞の中央値は、採用ケースで通常108、ストレス225ターン。下界腕は候補0。全29種類の盤面を公式v2と独立とで照合。重複盤面は採点を再利用した。同時間の効果、正式順位、未使用での採否は主張しない。

真距離下界は、人工乱順での最初の変更セルの視認時刻 t まで同じ盤面に沿って歩くという証明と、その時点から新しい物理盤面での最短距離 d を使う。その人工乱順内で新しい歩数は t+d 以上だが、実ケースへの改善保証にはならない。弱い旧版から大きな形を替えるのではなく、強い盤面の一部を守るのが狙い。

## 再現

実行部は [二重対照](../ahc054-dual-reference/REPRODUCE.md) の公式ツール、独立再生、more-none、m0 を共有。作業用コピーのルートへこのディレクトリの more/shadow-edit と manifests を置く。

    g++ -std=gnu++23 more/shadow-edit/solver.cpp -o build/shadow-edit
    python3 -B local/cohort.py newdev/shadowLocalA shadow-edit-natural-20261217 14
    python3 -B local/cohort.py newdev/shadowLocalE shadow-edit-stress-20261217 14 --stress
    cmp newdev/shadowLocalA/meta.csv manifests/natural.csv
    cmp newdev/shadowLocalE/meta.csv manifests/stress.csv
    python3 -B more/shadow-edit/measure.py newdev/shadowLocalA results/local-A --count 6
    python3 -B more/shadow-edit/measure.py newdev/shadowLocalE results/local-E --count 6

次は強い影を忘れず1回だけ構築し、残り時間を葉交換・旧盤面の追加・閉路交換に分ける。同じ予算で測定するまでは不採用。実測済みの本番最良（旧265位相当）はそのまま。
