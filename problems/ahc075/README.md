# AHC075: Testcase Generation（初回の独立実装）

[公式問題](https://atcoder.jp/contests/ahc075/tasks/ahc075_a) · [公式配布ツールと100件](https://img.atcoder.jp/ahc075/TfcMFUKQ.zip) · [読んで次の手を考える](../../docs/AHC_PLAYBOOK.md#1-答えの数を作る問題では解を動かす前に数え方を設計するahc075)

60枚のうち、最初の `m` 枚は `1,2,4,…`。部分和が `0..2^m−1` に1通りずつ分布する。
高位側は重み `b,c` の2群。各群から `i,j` 枚選べば、シフトは `ib+jc` で通り数は二項係数の積。
`x=k+1` とすると各シフトの寄与は `mult*clamp(x-shift,0,2^m)`。折れ点で傾きだけを更新し、目標を跨ぐ区間の整数境界2点を調べる。0あるいは1種類の高位だけに絞った版を対照とし、後者と同じ候補をすべて残して2群を追加した。

## 計測

| 集合 | 1群 | 2群込み | 改善／悪化 | 完全一致（2群込み） | 2群最大秒 |
|---|---:|---:|---:|---:|---:|
| 公式配布100件（seed 0〜99） | 2,325,930 | 2,523,354 | 81／0 | 0 | 0.062318 |
| 凍結後の独立生成150件（Python seed 750212） | 3,475,496 | 3,764,842 | 118／0 | 0 | 0.073314 |
| 境界13件 | 2,054,348 | 2,167,360 | 3／0 | 10 | 0.036668 |

全出力で60枚と閾値の範囲を検証。独立の[和ごとのC++ DP](count.cpp)で部分集合数を計算し、Pythonで `ceil(log2(v^scale)) = bit_length(v^scale−1)` を用いて整数丸めまで再現。Rust公式visの実行は未実施。本番の150件とは別入力なので、順位・1位との点数比較は未判定。実行時間は同じローカル環境での起動込み経過時間。境界集合は一様分布のスコアとは別集計。

## 再現

`TOOLS` は公式ZIPを展開した `tools` のパス。ZIP SHA-256 `c33b788945d4779d5a0903956b96b68e76f5ed3db18f705345dbbba82392cd14`。リポジトリのルートから実行。

```sh
mkdir -p build
g++ -std=c++23 -DAHC075_ONE_GROUP problems/ahc075/main.cpp -o build/ahc075_base
g++ -std=c++23 problems/ahc075/main.cpp -o build/ahc075
g++ -std=c++23 problems/ahc075/count.cpp -o build/ahc075_count
python3 problems/ahc075/benchmark.py build/ahc075_base build/ahc075 build/ahc075_count "$TOOLS/in" > build/ahc075_comparison.csv
```

## 次の実験

最後の1枚を外した累積 `F(t)` を固定し、`F(k)+F(k−w)=S` を考える。2変数が区分線形の各区間に入ると仮定すれば、整数の一次方程式に落とせる。小さなモデルで全列挙との差分テストから始める。狙いは完全一致率で、近似点を数千点伸ばすことではない。既存150件で候補を選んだ場合は、新seedで同じ採点をやり直す。公式visでも照合する。
