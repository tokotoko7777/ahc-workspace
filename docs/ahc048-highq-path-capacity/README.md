# AHC048: 集約路を1本に縮めた高qの容量テスト

**配置だけの合法性。現行114位相当の正式版はそのまま。** 配合は固定、
比較用ソルバやタイム枠の採点に混ぜない。
[高q貪欲の残量テープ](../ahc048-highq-tetra-tape/)とも独立。

動く境目は、各色の列に入る固定入口が集約路の1セルに隣接していればよい。
同色の残りは1本の連結パス、使った空きはその先頭から集約路へつながる。
選ぶkセルの後ろの壁を先に閉じ、手前の境目を開く。前がすべて乾いている
順序だけを守れば、線が折返しても成立する。パスと別のセルが隣接しても
初期の独立した壁を開けなければ短絡しない。

20×20の列0（幅1）を集約路にすると毎行19セルでK20/q19。K4/q95は
同じ右幅19の5行を1色の折返しパスに。集約路が途中の列なら、左右の幅wに
`ceil(q/w)`行の帯を置き、両側を詰めて色数が足りる列を探せる
（K13/q28、集約路列5）。両側間に色パスを通さない。

| 固定配合・公式gen新規 | 使用色パスのセル合計 | 操作 | 注入 | 壁操作 | 終端端数 |
|---|---:|---:|---:|---:|---:|
| K4/q95、折返し | 380 | 7,996 | 1,000 | 5,996 | 0g |
| K13/q28、両側折返し | 364 | 7,991 | 1,001 | 5,990 | 1g |
| K20/q19、各行直線 | 380 | 7,980 | 1,000 | 5,980 | 0g |

各1,000回、公式Rustと独立再生で合法・同一。固定の3色周期配合について、
独立再生の各CMY成分と指定配合との差の最大は3入力とも1.11e−16。
材料を廃棄操作せずに終端残量まで検査。壁数は動く入口3,000に、
次の境目（2,000 / 2,002 / 2,000）と補充時の分離（996 / 988 / 980）
を足したもの。点数を上げる配合生成や実時間はここで比べていない。

小さいq2..10の4,347列挙のうち合法1,707計画を2形状ずつ、計3,414盤面・
10,242回を有理数オラクルで独立検査。画素内の色・量、吐出の正確な1g、
混合後の集約路の乾燥、境目位置と残った純色・壁まで照合。
[容量の機械記録](results/capacity.json)を参照。

## 再現

```bash
sha256sum -c SHA256SUMS
mkdir -p run bin official
curl -fsSLo official/tools.zip https://img.atcoder.jp/ahc048/lI5DXOAV.zip
echo '109dae9526eb761204d32060e6c8ef791688809be9eea5d1d9821ff1e5c402eb  official/tools.zip' | sha256sum -c
unzip -q official/tools.zip -d official
cargo build --locked --manifest-path official/tools/Cargo.toml --release --bin gen --bin vis
tar -xzf results/inputs.tar.gz -C run
cp src/early_solver.cpp run/
g++ -std=c++23 src/unit_path.cpp -o bin/unit
g++ -std=c++23 src/path_capacity.cpp -o bin/path_capacity
./bin/unit
taskset -c 6 python3 src/check_path_capacity.py run/path-replay run/pathcap4 run/pathcap13 run/pathcap20
```

公式2,000はこの方式で回していない。主張は、固定された分数配合と
一定の純色密度をこれらの大きさの盤面でも崩さず再現できることだけ。
