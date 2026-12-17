# 再現

GNU C++23、Python3.10以上、Rust Cargo。基準は未変更の `src/incumbent.cpp`、公式配布ツールを使用。結果は固定仕事で、壁時間だけは環境によって変わり得る。役割4台の純粋評価は `src/majority_fit.hpp`、小規模全列挙は `src/test_fit.cpp`。

```bash
sha256sum -c SHA256SUMS
mkdir -p run bin official
curl -fsSL https://img.atcoder.jp/ahc051/jdd9gfQC.zip -o official/tools.zip
echo '7b6401fb897b9f6909934ebf41a802600c73c74c2cb8999d417fa00701daa054  official/tools.zip' | sha256sum -c
unzip -q official/tools.zip -d official
cargo build --locked --manifest-path official/tools/Cargo.toml --release --bin gen --bin vis
tar -xzf results/artefacts.tar.gz -C run
g++ -std=c++23 src/test_fit.cpp -o bin/test_fit2
./bin/test_fit2
python3 src/verify.py
g++ -std=c++23 src/geometry2.cpp -o bin/geometry2
python3 src/geometry2.py run/rebuild-fixed run/natural run/large-nat --bin bin/geometry2
python3 src/geometry2.py run/rebuild-mature run/natural run/large-nat --bin bin/geometry2 --mature
```

保存した入力のハッシュは `*/meta.csv`。生成し直すなら公式seed一覧を `official/formal-seeds.txt`（SHA256 `b61fb5678d480a79e25a50141403e14e8e245d5699e90aa53d4fad893e10dee8`）に入れて `python3 src/cases.py run/new-natural --count 12 development-natural`、大規模候補は `python3 src/cases.py run/new-large --count 6 --large development-large-filter`。これらは元の同名seedが `run/*/seeds.txt` にある状態では安全上拒否されるので、新しい作業ルートで行う。旧調整・配布・本番seedと既知の以前のストレス抽出前のseedも除外。正式版は研究候補とは別で `g++ -std=c++23 src/incumbent.cpp -o bin/incumbent` の1ファイル、追加CPU命令・リンクオプション不要。固定研究版も従来のソルバとヘッダを先頭へ連結し、同一出力が出ることを確認した。
