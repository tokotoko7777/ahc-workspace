# 再現

GNU C++23、Python3.9以上、公式Rust。ソース内にO3 pragma。本表は未提出の固定仕事研究。本番最良とは別。

```bash
sha256sum -c SHA256SUMS
mkdir -p bin run official/unpacked
curl -fsSL https://img.atcoder.jp/ahc063/EbfTtMTp.zip -o official/tools.zip
echo '1e33aa4e7fa4b6e08eac2b1dafb4e33ca8205fe2891809bd4264ed9abc4adaf0  official/tools.zip' | sha256sum -c
unzip -q official/tools.zip -d official/unpacked
(cd official/unpacked/tools && cargo build --release --bin gen --bin vis)
tar -xzf results/artefacts.tar.gz -C run
g++ -std=c++23 -I src src/test.cpp -o bin/test; ./bin/test
official/unpacked/tools/target/release/vis run/synthetic.in run/synthetic-old.out
official/unpacked/tools/target/release/vis run/synthetic.in run/synthetic.out
g++ -std=c++23 -DSTUDY src/incumbent.cpp -o bin/stock
g++ -std=c++23 -I src src/driver.cpp -o bin/driver
g++ -std=c++23 -I src src/driver2.cpp -o bin/driver2
g++ -std=c++23 -I src src/driver3.cpp -o bin/driver3
python3 src/verify.py
python3 src/frozen_refine.py run/re-run-ablate run/fixed16 run/natural run/dense --driver bin/driver3 --arms again late long_win long_neck long_nostable long_nolook long_plainlook
```

保存された旧出力で比較が再現できる。時間打ち切りの短い旧を作り直す場合は `python3 src/fixed.py run/re-run-base run/natural run/dense` だが、マシン性能で結果は異なり得る。`*/meta.csv` は入力ハッシュ。自然は公式genのデフォルト、高密度は `--N 16 --M 176 --C 7`、`*/seeds.txt` を入力に使った。公開本番seed listのSHA256 `daf8cb67f5deb3bcb35e3d34b97a3b7b7a3ee8da1fe1cbe24f39389ad64a6c85`、配布0〜999、既開発・保留は除外。

単体ビルド（固定研究用の旧出力は引数で渡す）:
```bash
{ printf '#define AHC063_TEST\n#include <bits/stdc++.h>\n'; cat src/incumbent.cpp src/reverse3.inc; sed -e '/^#define AHC063_TEST$/d' -e '/^#include "/d' src/driver3.cpp; } > run/driver3-single.cpp
g++ -std=c++23 run/driver3-single.cpp -o bin/driver3-single
bin/driver3-single run/fixed16/dense.0003.base.out long_neck 48000 30 < run/dense/in/0003.txt > run/standalone-check.out
cmp run/standalone-check.out run/ablate16/dense.0003.long_neck.out
```
