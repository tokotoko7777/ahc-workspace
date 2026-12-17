# AHC066：固定辞書・2配送の途中交換

保護を分ける。同一本番2,000の最高は途中登録840ms 1,576,088,147,563（298位相当）、首位kurakura 1,893,330,847,366との差16.76%。ソース da7f0d915fdc3a751632da7d11c061f05410d91dfb120a7500f76b325197737a。独立未使用の採用ゲートを越えず既定は前回の510ms、1,521,512,539,884（355位相当）、ソース819d11d0c561a56a299abbe963050a5c53feb0f7a70b1b617c88dfb980b9fc04。強い即登録840ms 1,575,009,666,572（299位相当）は別。二つの保護ソースを編集したり、別の正式結果と混ぜたりしない。

根拠は [公式問題と公式ツール](https://atcoder.jp/contests/ahc066/tasks/ahc066_a)、自分たちの [途中登録](https://github.com/tokotoko7777/ahc-workspace/tree/research/ahc-playbook/docs/ahc066-delayed-first-registration) と [辞書全姿勢写像](https://github.com/tokotoko7777/ahc-workspace/tree/research/ahc-playbook/docs/ahc066-semantic-macro-atlas)。公式ツールZIP SHA a320640f3cf55504c29e1083e4c030cbcaf09fd681b42f10f2b21035a2011505。正式入力・他人のコード・解説・提出は未使用。実行時間の採否はこの固定試験ではしない。

## 同じ仕事に対する厳密比較

保護ソルバの出力は各版・各ケース一度だけキャプチャ。その中の連続する二配送をすべて候補とし、旧出力と二つの腕に共通の窓リストを使う。前配送の完了直後から第2配送の完了直後までの開始・終了姿勢を固定。事前に終わった登録の終了後から始めることは許すが、窓内に記録M、交換Sを含む辞書、既存の非直送があれば除外。見つからない腕は合法な原出力のまま。追加の記録や新しい仮置きセルは使わない。

- **直送対照**: 両球それぞれを元の床から対応かごに直接運ぶ。AB/BAの両順を同じ窓端に対して厳密に最小化し、小さい方を取る。最後は同じ終了姿勢までの移動も含む。
- **途中交換**: Sが可能なのは二つの元床と二つのかごだけ。元にある球と手持ちの球を交換して一方を仮に残せる。終端の全床・手持ち・位置・向き・登録内容・記録中でないことを一致させる。
- 両方とも旧窓のキー数と展開数を超えない。先に1キー違う場合も、少ない展開を残すラベルを捨てない。キー層ごとに同一（姿勢、AとBの位置/手持ち）の最小展開を保存。過去層でキー・展開とも優る到達だけ枝刈り。移動残キーの逆BFSと、動かずSだけで球位置を直す残S数を足した下界を使う。PにSが混ざらないため二者の下界は加法的。状態メモリの事前上限32,000,000要素で、極端な長窓は両腕共通で除外し件数を残す。これは時間上限の調整ではない。
- 各腕で、重ならない窓の短縮量を区間DPで最大化。候補が直送とキー同点なら、展開が短くても直送にとどめる。窓ごとに展開数は元以下なので合成後も上限を破らない。適用後に全コマンドを別実装で再生し、公式visと以前の独立 verifier の両方で全搬出・キー数を確認。

同じ基準出力・窓・辞書・上限で有限空間を比較し、探索した状態数も保存する。途中交換の状態数は直送と等しくはなく、同時間と呼ばない。直送の単なる順序変更で得た点と、玉の仮置き・交換があって初めて稼いだ点を分ける。

## 再現

    g++ -std=c++23 swap_window66.cpp -o "$WORK/probe"
    "$WORK/probe" unit
    python3 -B swap_window_unit66.py --binary "$WORK/probe"
    python3 -B bench_swap_window66.py "$WORK/toy" --probe "$WORK/probe" \
      --vis "$VIS" --independent independent066.py --toy-only
    python3 -B bench_swap_window66.py "$WORK/dev" --gen "$GEN" --exclude "$FORMAL_SEED_METADATA" "$PRIOR_SEEDS" --prepare-only
    python3 -B bench_swap_window66.py "$WORK/dev" --probe "$WORK/probe" --vis "$VIS" \
      --independent independent066.py --baseline "adopted=$OLD" "formalbest=$HIST" --cases 0000 0001

OLD/HISTは保護ソースをそのままGNU C++23（O3 pragmaは先頭）でビルドした別実行体。--exclude には正式seed番号のメタデータと過去研究の使用済みseedを渡し、正式ケース自体は作らない。--casesを省けば予め固定した自然6件。出力はWORK内の入力manifest、各キャプチャ、腕別出力、標準出力JSONL。思いついた構成の合成1件の改善を、本番や自然6件へ外挿しない。
