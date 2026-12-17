# AHC048: 隣接配合補正の同経路公式再生

数値段階で選んだ隣接腕を、q95・K4の既存折り返し4経路にそのまま流した。基準も同じ経路に流し、q19の配合を偽らず5倍したもの。出力初期盤面、目標順、使う色、使う1gバッチの総量、材料と操作の計数は同じ。二方式の違いは各目標の配合量のみ。数値段階の9件をそのまま使用した合法確認で、未使用性能評価ではない。

|K4ケースの固定再生|公式絶対費用↓|注入|全操作|材料罰|
|---|---:|---:|---:|---:|
|q19×5、補正なし|9,926,646|9,007|60,878|4,904|
|q19×5、隣接の逆向き色移し|9,723,002|9,007|60,878|4,904|
 
差−203,644（−2.0515%）、9W0T0L、悪化0、最大改善43,951。出力18本すべてRust公式と独立2方式の連結成分/混色採点が一致し、全18,000回の色を配合と照合（各成分の最大差8.89e−16）。廃棄なし、終了の残量も一致。公開の公式生成K4だけで、114位相当の正式2,000・提出・順位計算をしていない。元の正式版にはK4で動く分数枝はなく、ここでの「基準」は元の正式版ではない。
 
容量境界は、collectorの1縦列を除く380マス。q19×mなら1本の列をm行×19列の蛇行にでき、K×m≤20まで。q95はK4だけ。他Kで同じ構造が使える下のmはあるが、基礎配合の作り方・細かくした時の効果は未検証。次の実戦比較では同上限の現行整数、同計算の影、補正しないq95、補正したq95を別にする。 
   
## ファイルと再現
   
[事前プロトコル](protocol/TETRA_BALANCE_RENDER_PROTOCOL.md)、
[各ケース公式点](results/scores.csv)、
[公式採点と独立採点の集計](results/summary.json)、
[壁配置・全出力・採点stdout](results/operations.tar.gz)。入力と固定配合・提案の厳密照合は[数値段階の記録](../ahc048-residue-tape-balance-fixed/)。
 
```bash
sha256sum -c SHA256SUMS
mkdir -p run/ledgers bin official
v=../ahc048-residue-tape-balance-fixed/results
tar -xzf "$v/inputs.tar.gz" -C run
tar -xzf "$v/ledgers.tar.gz" -C run/ledgers
cp "$v/"{verified.tsv,plans.tsv,base.tsv} run/ledgers/
curl -fsSLo official/tools.zip https://img.atcoder.jp/ahc048/lI5DXOAV.zip
echo '109dae9526eb761204d32060e6c8ef791688809be9eea5d1d9821ff1e5c402eb  official/tools.zip' | sha256sum -c
unzip -q official/tools.zip -d official
(cd official/tools && cargo build --release --bin vis)
g++ -std=c++23 src/tetra_balance_render.cpp -o bin/tetra_balance_render
python3 -u src/check_tetra_balance_render.py run/ledgers run/official-replay run/tetra-balance-{nat,wide,short}
cmp results/scores.csv run/official-replay/scores.csv
```
 
[公式問題文と配布物](https://atcoder.jp/contests/ahc048/tasks/ahc048_a)のみ。実験の操作・配合は自作。再生は制限時間の測定ではない。
