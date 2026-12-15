# 実験腕と再現

cross.patch と skyline.patch は prune-prior.cpp に当てる。hedge.patch は候補candidate.cppに当てる。既存ファイルを上書きせず、別ファイルとして出力できる。

    patch -s -o ../experiment.cpp prune-prior.cpp experiments/skyline.patch
    g++ -std=gnu++23 -DAHC025_CHAIN_MODE=3 -DAHC025_CHAIN_MIN_RATIO=10 -DAHC025_SKYLINE=1 -DAHC025_CERT_DIAGNOSTICS ../experiment.cpp -o ../experiment

- dev / pilot: cross.patchで、CHAIN_MODE=1は一交換の階段、2は連続交換、3は混合。いずれも初回比較ではDOMINANCE=0、混合の前半を旧版にする版はCHAIN_PREFIX=45。枝刈り対照はCHAIN_MODE=0か元のprune-prior。低Qを含むため、最良の切替前候補も保存した。
- top-dev / top-pilot / transition: skyline.patch、CHAIN_MODE=3、CHAIN_MIN_RATIO=10、DOMINANCE=1。SKYLINE=1で同じ組対の証明再利用、CHAIN_DEPTH=6で1つの列への最大比較を追加した。4問・履歴ありを既定に凍結。
- hedge: 初期分割から旧版と候補版をそれぞれ半分の比較枠で走らせ、その二つを合法な最大2比較で厳密に比較する。D=2の別32脚で最良版に負けたため不採用。候補と違う新コードのため、この腕について本番スコアを推定しない。

定数の正式な接頭辞は AHC025_。独立評価は measure.py と bench.py、ローカルの入力生成は generate.py。最終用seedを過去の実験と混ぜない。
