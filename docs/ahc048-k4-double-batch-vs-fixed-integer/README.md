# AHC048: 2レーン固定6の現行整数対照（追加測定）
 
物理固定6の**同じ入力**に保護済み114位相当版のK4整数モードをCPU6の個別時間で実行し、新方式の現行差を診断。2026-12-17 16:11:30–16:11:44 JST排他。旧6、すでに別途固定した2レーンq38 6、すべてRust公式と独立2方式一致。新方式はこのとき同時間に計測しておらず、次の統合ソルバの採否や本番再現ではない。
 
|公開入力条件|現行整数|固定q38 2レーン|勝敗|
|---|---:|---:|---:|
|全無制約レシピが収まる4件|992,585|240,300（−75.79%）|4W0L|
|T=4000の短T2（部分選択しかできない）|389,883|2,287,149|0W2L|
 
長Tの各改善124,826〜283,090、旧最大wall2.336524秒。短Tは適用外にする。
 
十分条件の厳密式と4腕採否は新規開発の記録に分離。旧正式2,000は触らず、順位更新なし。基礎固定と入力、色配合は[物理固定の記録](../ahc048-k4-double-batch-path-fixed/)。
 
```bash
sha256sum -c SHA256SUMS
mkdir -p run bin
tar -xzf ../ahc048-k4-double-batch-path-fixed/results/inputs.tar.gz -C run
g++ -std=c++23 src/render_only.cpp -o bin/render_only
# 公式 vis は物理固定の各READMEの記載どおりビルド。
flock -x /workspace/shared/ahc-matched-benchmark.lock taskset -c 6 \
  python3 src/compare_k4_cross_integer.py run/local-comp ../ahc048-k4-double-batch-path-fixed/results/scores.csv run/k4-cross-{nat,wide,short}
```
