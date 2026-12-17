# 再現手順

GNU C++23、Python3.10以上、Rust/Cargo。公式ZIP・seedsのSHAを固定。凍結したポートフォリオの単体ソースは `src/portfolio.cpp`。研究で使う入力と48個の一意な固定出力をアーカイブに入れ、同じ出力を再生成する後続の腕はログとハッシュを共有する。測定は用意済みの候補に対する固定仕事で、時間に基づく順位判断はしない。

```bash
sha256sum -c SHA256SUMS
mkdir -p run bin official
curl -fsSL https://img.atcoder.jp/ahc048/lI5DXOAV.zip -o official/tools.zip
echo '109dae9526eb761204d32060e6c8ef791688809be9eea5d1d9821ff1e5c402eb  official/tools.zip' | sha256sum -c
unzip -q official/tools.zip -d official
cargo build --locked --manifest-path official/tools/Cargo.toml --release --bin gen --bin vis
tar -xzf results/artefacts.tar.gz -C run
g++ -std=c++23 src/unit_residue_bound.cpp -o bin/unit_residue_bound
./bin/unit_residue_bound
python3 src/verify_fixed.py
g++ -std=c++23 src/residue.cpp -o bin/residue
g++ -std=c++23 src/residue_fast.cpp -o bin/residue_fast
g++ -std=c++23 src/residue_bound.cpp -o bin/residue_bound
python3 src/measure_residue.py run/re-fixed run/natural run/high run/wide run/tight
python3 src/measure_fast.py run/re-fast run/natural run/high run/wide run/tight
python3 src/measure_bound.py run/re-bound run/natural run/high run/wide run/tight
```

旧凍結版自体は `g++ -std=c++23 src/portfolio.cpp -o bin/portfolio` の1ファイル。研究版も次の一体化で追加のincludeパスなしでビルドできる（実験用の出力先は引数）。

```bash
{ printf '#define AHC048_UNIT\n'; cat src/portfolio.cpp; sed -e '/^#define AHC048_UNIT$/d' -e '/^#include "portfolio.cpp"$/d' src/residue48_bound.hpp; sed '/^#include "residue48_bound.hpp"$/d' src/residue_bound.cpp; } > run/bound-single.cpp
g++ -std=c++23 run/bound-single.cpp -o bin/bound-single
bin/bound-single run/check < run/high/in/0000.txt
cmp run/check.bound.out run/fixed24/high.0000.cost.out
```

新規公式gen用 `src/cases.py`（本番seed、以前の開発・保留、配布0〜4999を除外）。保存済み入力は `run/*/meta.csv` にSHAを付けた。新規フォルダから旧全seedを `official/formal-seeds.txt` に置く場合のSHAは `e93b5367e87f49c8fe325dbeb0f8daa331d23481c1eb533ff032c7978e39ae04`。
