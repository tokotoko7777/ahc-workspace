# AHC068: 等長ルートの再選択と、離れた交換の合成

未使用24件・同じ260msで、旧方針の再スタート＋同じ合成処理 **32,561 → 29,883手（−8.22%、24勝）**。通常のGNU C++23単一ファイル（1,680ms）でも別未使用12件すべてで改善。公式配布100件は **635,532,772点**。本番150ケースは公開確認できず、首位比較は未判定。

## 出発点と、発想を変えた場所

- [main 9fb8153](https://github.com/tokotoko7777/ahc-workspace/tree/9fb81532ac1f2092309b1e2887756e6c590c4d/problems/ahc068) は `.gitkeep` のみ。[active strips 532a0cf](https://github.com/tokotoko7777/ahc-workspace/tree/532a0cf2a83e82849153637b8279bbd0d5c08d20) と [collateral wide 02a539a](https://github.com/tokotoko7777/ahc-workspace/tree/02a539aa8e143b7e5f56313c4c1f7235bab8c9be) を確認、関連PRなし。後者を固定し、ローカルソースとライブラリのGit blobが一致することを確認。凍結旧版の単一ファイルは、配布100件で過去と完全に同じ **140,941手、620,786,380点**。未使用24件でも共通初期版と出力バイトが一致した。
- [過去の取消研究](../ahc068-permutation-cancellation/README.md) は、基準版の公式200ケースで実測の短縮は0件。今回は取消だけ再試行せず、動かすカードが予定交換に同乗できる、という以前のユーザーの着想を、**構築中の経路選択**と**出力列の等価合成**の2箇所で利用した。

### ルートをBFSの最初の親に固定しない

既存方式は、1枚のカードを目的セルへ運ぶ最短操作列をBFSの親で一本に決め、その列上の各手を幅広くして周りのカードも動かしていた。今回も対象カードの残り最短手数を増やさない。ただし **次の層に達する異なる着地点** をすべて候補にし、現在の盤面で動くカード全体の壁付き最短距離の減少を比べる。各着地点に対してoffsetと左右の付加幅を調べ直す。

例: 同じ残り2手の候補が上下に分かれていれば、どちらも対象カードは1手進む。「次に触るカードまで目的側に運ぶ」幅を持つ側を選ぶ。1手実行すると周囲のカードの位置が更新されるので、その後も初めのBFS親に戻らず、**今の盤面**を使って次を再評価する。これは盤面全部の時空間探索ではなく、対象カードの最短層を固定しつつ、同乗効果を毎手の選択に反映する案。

### 取消ゼロだった列でも、右端・左端へ運ぶと1手にできる

操作が時間順に `A, M, B`、中間の等価置換が `M` のとき、`M,A'` に置換するなら `A'=B M A M⁻¹`、`A'',M` に置換するなら `A''=M⁻¹ B M A` が必要。片側の交換ペアを中間の置換で反対側に運び、もう片側と合成する。結果が恒等置換なら両操作を消す。**恒等でなくても合法な半分交換1枚**なら2手を1手へ置き換えられる。矩形の範囲・壁・分割方向・写像を全て照合する。右端だけ8手窓と、両端24手窓を比較した。部分列の総置換が等しいので、元の正解盤面を変えることはない。

配布100件の固定した同一旧列を元に、右端だけで140,941→140,480手、両端では **139,785手**（100件改善）。両端のうち1,112手は2→1の矩形合成、残り44手は22組の恒等取消。以前の実験の「単独取消0件」と矛盾しない。今回の主な短縮は、相殺でなく合法な置換への合成である。400合成列で全位置の置換が一致し、壁付き距離評価のペア差分も25,600件で直接再生と一致。

## 等時間の比較と、負の結果

| 260ms・総操作数 ↓ | 開発16 | 未使用24 |
| --- | ---: | ---: |
| 元の固定ソルバ | 22,514 | 33,618 |
| 旧方式を再スタート | 21,845 | 32,651 |
| 旧方式＋両端の合成 | 21,776 | 32,561 |
| 等長ルートの再選択のみ | 20,135 | 29,987 |
| **等長ルート＋両端の合成** | **20,055** | **29,883** |

- 未使用24件の候補はすべて整列。同じ合成を旧方式に掛けた対照に対して、ケースごとの短縮は34〜378手。公式スコア150,500,224→153,241,133点。
- 旧方式よりも対象カードを遠回りさせるのではなく整数手数の同じ層だけを比較した。正しい位置への評価を強める腕は開発20,606手、選定版より悪い。壁付き距離の総減少をまず利用し、正位置へのボーナスは常に上げればよいわけではないと判断した。
- 全盤面の有利な交換を先に行う案、幅広矩形と幅1を同じ指標で比べる案、停滞時だけ一時悪化を許す2手案、粗い区画の一致を先に増やす案はいずれも旧版再スタートを超えなかった。例えば同260ms開発16件で広幅だけの先行交換22,351手、旧版の再スタート21,809手。差分自体は正確でも、不必要な先行交換を回収できなければ実手数は下がらない。
- 通常のGNU C++23単一ファイル・1,680ms、別未使用12件では同じ合成付き対照15,497→**14,434手**（−6.86%、12勝、対照75,876,316→77,029,995点）。候補最大wall **1.686660秒**。
- 公式配布100件の260ms: 同じ合成付き対照136,551→**126,850手**（9,701手減、100勝）。公式点625,238,383→**635,532,772点**。本番150ケースの値ではない。
- 開発・負の腕・別未使用・配布の固定列診断を含め **1,132出力**で正順整列・長方形合法・公式Rustと独立採点が全件一致。タイマー実験は腕を同一CPUに固定して逐次・順序を循環、採点時間を除いた。時間区切りのため、機械負荷に応じて同じソースでも探索結果は若干変わる。

## 再現

Python標準ライブラリ、GNU C++23、公式Rustツール。CPU 7/8/6 が使えないマシンでは `--cpu` を変更。提出用は `candidate.cpp` だけでよく、追加の最適化フラグは不要。

```sh
curl -L https://img.atcoder.jp/ahc068/FCpa2O61.zip -o official.zip
unzip -q official.zip -d official
(cd official/tools && cargo build --locked --release --bin gen --bin vis)
bin=official/tools/target/release
for g in dev blind full; do "$bin/gen" "$g.seeds" --dir "$g"; done
python3 bundle.py | cmp - candidate.cpp
g++ -std=c++23 candidate.cpp -o candidate
g++ -std=c++23 baseline_single.cpp -o baseline_single
g++ -std=c++23 -DAHC068_FIXED=1 candidate.cpp -o common_final
g++ -std=c++23 -DAHC068_ARM=0 candidate.cpp -o full16
g++ -std=c++23 -DAHC068_MS=260 candidate.cpp -o blind15
g++ -std=c++23 -DAHC068_MS=260 -DAHC068_ARM=0 candidate.cpp -o blind16
for a in 0 11; do
  g++ -std=c++23 -DAHC068_MS=260 -DAHC068_ARM=$a -DAHC068_FUSION=0 candidate.cpp -o blind$a
done
python3 verify.py "$bin/vis" blind blind.seeds replay_blind.csv ./baseline_single ./common_final ./blind0 ./blind11 ./blind15 ./blind16
python3 verify.py "$bin/vis" full full.seeds replay_full.csv ./baseline_single ./full16 ./candidate
python3 verify.py "$bin/vis" official/tools/in distributed.seeds replay_public.csv ./baseline_single ./blind16 ./blind15 --cpu 8
g++ -std=c++23 fuse_control.cpp -o fixed_right
g++ -std=c++23 -DAHC068_PASS=2 fuse_control.cpp -o fixed_both
python3 verify.py "$bin/vis" official/tools/in distributed.seeds replay_fixed.csv ./baseline_single ./fixed_right ./fixed_both --cpu 6
python3 summarize.py replay_blind.csv replay_full.csv replay_public.csv replay_fixed.csv
g++ -std=c++23 project_test.cpp -o project_test && ./project_test
g++ -std=c++23 library-proposal/test.cpp -o library_test && ./library_test
```

前処理・粗い整列を試した版、等長経路を試した版、両端合成の開発版も同梱した。[採否規定](ACCEPTANCE.md)／[公式証跡](OFFICIAL_EVIDENCE.md)／[ケース別結果](case-results/)／[次の具体案](NEXT_EXPERIMENT.md)／[汎用部品案](LIBRARY_FEEDBACK.md)。
