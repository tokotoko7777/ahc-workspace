# AHC064: 必須窓による並列詰めと、退避を省く即時配送

**採用候補。未使用24件の同350msで 2,037 → 1,822ターン（−10.55%、24勝）。** 元の最良枝の固定33計画では2,256ターン。通常GNU C++23ビルド（1,760ms）でも別の未使用12件で1,000 → 901ターン、12勝。完全整列では得点が `5000−ターン数` なので、100ケース・350msの公式配布入力では旧版490,663点、同時間対照491,522点、候補492,366点。公式本番の元150ケースではないため、歴代1位比較は **未判定**。

## 出発点と調べた内容

- [main 9fb8153](https://github.com/tokotoko7777/ahc-workspace/tree/9fb81532ac1f2092309b1e2887756e6c590c9c4d/problems/ahc064): `.gitkeep`のみ。
- [critical-turn-packing 63185be](https://github.com/tokotoko7777/ahc-workspace/tree/63185be0c9a50743d00f846f73ca5f1ffab597e7/problems/ahc064) と [extraction-order-portfolio ab9244e](https://github.com/tokotoko7777/ahc-workspace/tree/ab9244e54098611bbb35a322da00472d9bb95527/problems/ahc064): 後者が固定1＋無作為32計画の最良版。関連PR検索には該当なし。過去には操作数を減らす取出し誘導が、むしろ並列ターンを悪化させた。参加者コード・解説は利用していない。
- `baseline.cpp` は凍結した旧ソースそのもの。ハッシュ `e6f9482740cf58d69b521dad2dd4eea9bcb431fd2a862f52c0aa3c3b672cfb83`。`baseline_single.cpp` は同一コードを結合し、冒頭O3を追加した測定用。`candidate.cpp` の SHA-256 は `bd14f4af9c02dcded18efb4cc9e2f3b853982dc598cebe3030d65e739fddb7f6`。

## 固定トレースで切り分ける

操作を両端トラックの使用順でDAG化すると、その制約を守る限り各トラックの車両列と容量推移が変わらない。並列化は「現在の前駆を消化し、出発線番号と待避線番号がともに厳密増加する操作を採る」。旧版は最大数と残り鎖長の二方式で詰める。

試行地平 `H` に対する各操作の必須窓は `[最長前駆鎖, H−最長後続鎖+1]`。任意の区間に必須窓が丸ごと入っている操作を出発線昇順・同値待避線降順に置く。待避線の最長非増加部分列は全組が相互に競合するので、その長さが区間幅以上＋1なら `H` は不可能。この幅は小さい端点グリッド上の最大和で算出し、等しい端点の重複も含める。逆方向（全区間通過なら可）は主張しない。

| 旧版の33本を固定 | トレース数 | 旧詰め平均 | 単純下界平均 | 窓下界平均 | 局所厳密詰め平均 | 各ケースの最良計画を足したターン |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 開発 16 | 528 | 106.235 | 83.723 | 86.553 | 98.417 | 1,495 → 1,370 |
| 固定診断の別24 | 792 | 106.665 | 84.672 | 87.400 | 98.756 | 2,284 → 2,092 |

窓下界は1,318/1,320本で単純下界より強く、操作の入替えなしの局所厳密詰めは1,319/1,320本で短縮。窓の前後を固定し、中の5・7・10・13ターンだけを探索する。ready集合の極大非交差集合だけで足りる。いま同時に置ける操作を前倒ししても、後続・ほかの操作の順序は壊さないからである。時間を縮め切れなければ元の合法解を残す。診断ではノード予算超過は2回（未使用診断側は0回）。最良スケジュールを評価できたことと、下界を求めただけのことは区別する。

## 別の構造を加える

旧抽出は希望車両の手前をいったん全部退避し、抽出後に戻す。新案は、手前の車両が他の出発線でちょうど次にほしい車両なら **その場で本配送** する。同じ出発線の連番もまとめ、退避で塞がっている出発線は見送る。目標取り出し直後にも待避線の先頭から直送を繰り返す変種を混ぜる。残りの車両を10ビットで扱い、旧方式の候補生成も同じ操作まで再現した。詰めと抽出を独立に切り替え、改善箇所を分けて測った。

| 350ms、完全整列に必要なターンの合計 ↓ | 開発16 | 未使用24 |
| --- | ---: | ---: |
| 元の旧版・固定33計画 | 1,495 | 2,256 |
| 同時間に無作為抽出を追加 (arm 0) | 1,366 | 2,037 |
| 局所厳密詰めだけ追加 (arm 1) | 1,265 | 1,899 |
| 取出し途中の直送だけ追加 (arm 2) | 1,299 | 1,946 |
| 両方 (arm 3、凍結候補) | **1,222** | **1,822** |

- 未使用24件の候補は等予算比で最小4・中央値9・最大14ターン短縮。操作数中央値は対照237.5→候補207。詰めだけでは操作数中央値237なので、抽出の変更と並列詰めの効果を分離できる。
- 350msの未使用で候補の探索計画数中央値10,961.5、等時間対照11,011.5。単にサンプル数を増やして勝ったのではない。候補が直送を選んだのは23件。直送が不利な場合の旧方式も残す。
- 固定33計画の旧版と高速版は、公式配布100件×33本の操作リストとパックターンが全件一致。未使用24件の固定仕事のプロセス実測中央値32.59ms→4.80ms（約6.79倍）。これは同一作業の高速化であって、350msの実行時間が6.79倍という意味ではない。
- 通常ビルドの未使用12件は旧固定1,120、1,760msの対照1,000、候補901。候補の最大wallは **1.767937秒**、対照は1.772485秒。固定開発/未使用と公式配布100件の短時間腕を含む計576出力が完全整列し、独立再生と公式Rust採点の一致576/576。ソルバーは同一CPUに固定し逐次実行。腕の順はケースごとに循環し、計時にはプロセス起動を含み、採点時間は含めない。
- 2,500合成DAG・6,738地平で局所厳密ソルバーは列挙oracleと一致。窓下界は435件で単純下界より強いが、257地平では否定できなかった。別の2次元競合グリッド部品も全列挙3,500件と一致。

## 再現

Pythonは標準ライブラリのみ。Linux GNU C++23の例。CPU 7/8/6 がない環境では `--cpu` や `taskset` のCPU番号を使えるものに変更する。時計打ち切り腕の厳密な再現はマシン負荷に依存する。固定トレース診断と合成テストは決定的。

```sh
curl -L https://img.atcoder.jp/ahc064/fLqO0Ras.zip -o ahc064-tools.zip
unzip -q ahc064-tools.zip -d official
(cd official/tools && cargo build --locked --release --bin gen --bin vis)
bin=official/tools/target/release
for g in dev hold blind full; do "$bin/gen" "$g.seeds" --dir "$g"; done

python3 bundle_study.py | cmp - candidate.cpp
g++ -std=c++23 candidate.cpp -o candidate
g++ -std=c++23 -DAHC064_ARM=0 candidate.cpp -o full0
g++ -std=c++23 baseline_single.cpp -o baseline_single
g++ -std=c++23 -DAHC064_N=32 candidate.cpp -o common
for a in 0 1 2 3; do
  g++ -std=c++23 -DAHC064_MS=350 -DAHC064_ARM=$a candidate.cpp -o blind$a
  g++ -std=c++23 -DAHC064_MS=350 -DAHC064_ARM=$a dev_pre_freeze.cpp -o dev$a
done
python3 verify.py "$bin/vis" dev dev.seeds new_dev.csv ./baseline_single ./common ./dev0 ./dev1 ./dev2 ./dev3
python3 verify.py "$bin/vis" blind blind.seeds new_blind.csv ./baseline_single ./common ./blind0 ./blind1 ./blind2 ./blind3
python3 verify.py "$bin/vis" full full.seeds new_full.csv ./baseline_single ./full0 ./candidate
python3 verify.py "$bin/vis" official/tools/in distributed.seeds new_distributed.csv ./baseline_single ./blind0 ./blind3
python3 summarize.py new_dev.csv new_blind.csv new_full.csv new_distributed.csv

g++ -std=c++23 packing_test.cpp -o packing_test && ./packing_test
g++ -std=c++23 library-proposal/test.cpp -o clique_test && ./clique_test
g++ -std=c++23 trace_baseline.cpp -o trace_baseline
g++ -std=c++23 trace_check.cpp -o trace_check
g++ -std=c++23 diag.cpp -o diag
python3 trace_check.py official/tools/in
for g in dev hold; do python3 fixed_study.py "$g" "$g.seeds" "new_diag_$g.csv"; done
```

当時の明細は [case-results/](case-results/)。採否条件は [凍結メモ](ACCEPTANCE.md)、本番未判定の理由は [公式証跡](OFFICIAL_EVIDENCE.md)、次の実装は [長窓ビーム](NEXT_EXPERIMENT.md)。汎用部品案と速度面の不便は [ライブラリメモ](LIBRARY_FEEDBACK.md)。
