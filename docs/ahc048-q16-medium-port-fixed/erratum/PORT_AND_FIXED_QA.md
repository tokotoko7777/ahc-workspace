# AHC048 中T限定q16：GNU++23単体移植と固定再現

保護元は正式106位相当のソース `c66a9be2d18df6abcae7b46edabd3321748ae28039623d8ee3caeb6ff7982919`、実行体 `61f3368e1ee59d170eea1693bfd847ca36890091c2483b4dc41cce6b43e20490`。上書きしない。不採用の広域固定18件の結果から出した**別仮説**の移植のみ。自然gen、同時間実行、順位評価、正式、q19静的17/spillはこのstageで実行しない。

## 変更点

- **K15–20、14,000≤T<24,000**、N20/H1000のみ。K4/K5/K6、短T、上端24,000以上は既定枝を丸ごと残す。A=`k6-portfolio 0`（別の既定実行体）、B=`q16-shadow 0`、D=`q16-portfolio 0`。新TUは引数なしでもD。A/B/Dで既存のK4/K5/K6フラグは同じ。BもDと同じ配合、物理、コスト境界、ハッシュを計算し、Bだけ最後の採択を禁止。
- 固定q16の全Kから1～3支持の全122,570候補以下、CMYを10^5倍整数、厳密なKD探索。同点は支持数、色/量の6組の並びが小さい方。同距離の箱は捨てない。純色は全色直送。23本の長さ16の独立レーン、20セル集約路、左3本蛇行、右20本直線と、事前確保→切る→開く→提供→解放をPythonの版から移している。Q=16のみ、分母、色、順番を変えない。T≥14,000ではこのモデル上の予測保証B=P≤23、O≤10,038。実行時間や優位得点の保証とは別。
- 確定誤差は整数平方距離の平方根に10^8の共通スケールを掛けた厳密整数上下界（GNU `__uint128_t`）。丸め上下界が同じ場合だけ既定と絶対費用を比較。異なる・未完・非法のときは候補を破棄。比較は厳密に小さい値のみ、同点は旧のまま。
- 時計原点は旧の `start`、全体 `start+2400ms` と既存後段予約は維持。旧分数前段（既存の255ms）に手を付けず、**元の完全に合法な貪欲初期解を作った後**、時限探索前に候補を作る。q16の締切は `min(now+100ms, global−80ms)`。開始の余裕3msがなければ候補なし。生成・比較器・KD・各16/32提供のチェックと終端チェック。資源不足、構築/丸めの例外、打切りの途中状態はstdoutへ書かず、旧の完成状態を保護。固定仕事CLIの第二引数1以上は実行時間の上限を測らない既存研究モードで、ライブ検証には0のみ。
- `Q16MEDIUM` の complete / stop、recipe/physicalハッシュ、P/B/V/O/残、最終選択を同系統から記録。テープ/盤面のSHAは両方の実物を比較する固定検査で記録。独立整数再生は固定のQAのみ、ライブで全盤を何度も巡回しない。

## 二つの翻訳単位を組み立てる

このファイル群と同じディレクトリに、旧ソースのパスを指定。追加ライブラリ不要、GNU C++23、各TUの冒頭に実適用されたO3 pragma。 `--out` は既存ファイルを上書きしない。

    python3 -B assemble_q16_medium.py solver --base "$FORMAL/src/k6_optin_single.cpp" \
      --inc q16_medium48.inc --out q16_medium_single.cpp
    python3 -B assemble_q16_medium.py fixed --inc q16_medium48.inc \
      --probe q16_medium_probe.cpp --out q16_medium_probe_single.cpp
    sha256sum -c GENERATED_TUS.sha256
    g++ -std=gnu++23 q16_medium_single.cpp -o q16_portfolio
    g++ -std=gnu++23 q16_medium_probe_single.cpp -o q16_fixed_probe

## 固定仕事のQA、親の枠が空いた後

`$FORMAL` は凍結106の `src/`、`bin/`、`run/solo-gen/solo.csv` を含む。 `$FIXTURES` は既存q16合成資料、`$EXACT` は独立C++整数再生 `replay_q19_exact`（qをヘッダから読む）、`$VIS` は公式Rust、`$FIXED_RUN` は確定済み22のrun木。作成先は存在しない新規フォルダ。どれも新入力は生成しない。

    python3 -B verify_q16_port.py toy --out proof-toy --fixtures "$FIXTURES" \
      --probe ./q16_fixed_probe --exact "$EXACT" --vis "$VIS"
    python3 -B verify_q16_port.py known --out proof-known --old-run "$FIXED_RUN" \
      --probe ./q16_fixed_probe --exact "$EXACT" --vis "$VIS"
    python3 -B verify_q16_port.py modes --out proof-modes --old-run "$FIXED_RUN" \
      --old "$FORMAL/bin/BD-optin" --candidate ./q16_portfolio --vis "$VIS" \
      --old-src "$FORMAL/src" --k45-metadata "$FORMAL/run/solo-gen/solo.csv"

- `toy`: C++48問KD対全候補、同点、圧力P=23、材料/手数、強制打切り→旧採択に加え、3合法の公式445/445/1と整数、以前の非法1（供給5/9g、公式0）を分ける。既存3盤面はバイト一致。
- `known`: 既知18のうち中Tと長Tは**移植の再現**だけに同じ凍結テープを比較。C++で全支持からふたたび作ったテープと出力を、既存Python版の実物と両方バイト一致、公式＋整数を再確認。長Tの営業モードで候補を動かす意味ではない。
- `modes`: 既知2のA/B/Dを固定仕事1で、AとBの旧出力が同一、B/D候補の配合/物理・計算量ハッシュが同じ、Dが公式に旧より小さい候補だけ採用。一旦候補が完成しなくても旧を保護する動作は人工打切りで検証。非適用4＋既知K4/K5旧有効の2では候補ログなし、A/B/Dの出力完全一致。公式＋独立BFS/bitを照合する。いずれも壁時計の優劣を測らない。公式2,000と初見の中Tを開けない。

このstageの子側ではGNU C++23の `-fsyntax-only` とコンパイル時実評価まで。固定probeの4点KD対総当り・重複色、圧力23・総額445と全純色追加・同点と丸めの `static_assert` が通過。書込みが許可された親の別stageで実行体をビルドし、上記の固定QAを行うまでは実行結果を主張しない。

次の27主＋6非適用の初見・同時間の規約は既出の `NEXT_Q16_MEDIUM_TIME.md` のまま（最上部中T対照も含む）。今回も新規生成は行わず、並行q19の独立除外に発行があった場合は、その全seedとハッシュを旧既知/q16全512に合流してから別途凍結する。正式・mainは変更しない。
