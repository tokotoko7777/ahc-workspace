# AHC051: 早く確定した流れと合流後の流れを別の出口に送る

**採否用の同時間へ進めず。本番同一2,000件は515,283,410,018（76位相当）を維持。** 首位eijirou 1,721,504,233,142（標準1,183人、共通ケース別基準）。[既存凍結版](https://github.com/tokotoko7777/ahc-workspace/tree/research/ahc-playbook/docs/ahc051-dag-augmentation) / [公式問題](https://atcoder.jp/contests/ahc051/tasks/ahc051_a)。公式本番入力は使っていない。

## 条件を固定した比較

成長済み固定盤面の公式gen自然12・大規模6を全件使う。各盤面で、元の分別器の流入量×旧2出口の成功確率差の絶対値和で並べ、先頭18起点の最初に見つかった合法な4台の合流を調べた。各合流に同じ厳密混合型を使い、**元の共通A/Bの利得だけ**で上位3・中央値1（重複なし）を選定。候補へ独立配線した結果は選び方に使っていない。[凍結プロトコル](PORT_PROTOCOL.md) SHA-256 `70f85d5b57932b342ace190bcb9c02aa3ac001f0f838e22e08341ce1c2654569`。61ブロックについて、4台の型・位置と処理場所の割当てを固定し、次を比較した。

- **元A/B**: 既存の両出口を全く変えない。
- **ペア再配線**: 早期確定Aと同点後Aを同じ別装置へ、早期確定Bと同点後Bも同じ別装置へ送れる。現物の全交差を検査し、候補内のペアの最大値。
- **4ポート**: 早期A/Bと同点後A/Bを別々に選べる。ポートごとの上位8行先に元とペア最適の行先を足し、その積集合を枝刈りして比較。全設置の無制限の組合せ最適ではない。

## 質量と合法性を別に検査

種類別流入量をF、4台の向きをそろえた確率をq0..q3とする。4ポートの質量は `F*q0*q1`、`F*(1−q0)*(1−q2)`、`H*q3`、`H*(1−q3)`。ただし `H=F*(q0*(1−q1)+(1−q0)*q2)`。ポートの質量に行先以降の種類別正着率を掛けて足す。

各行先を旧グラフにおける起点自身・実祖先から除外する。追加3台に元の侵入辺はないので、追加ポートから旧の行先を経由してどの追加台にも戻れない。したがって、起点へのFや、合法行先から先の旧経路のVは変わらない。以前の順序より前でも祖先でなければ可。使われていない既設ベルトも含め、4ポートを除く新旧全ベルトと各候補を交差判定し、採用した4辺同士も全対を判定する。明示的な共通端点だけが例外。

両案とも、旧と新の4ポートの質量差を下流で足し込み、合流も含め6,720頂点で全再生と照合（最大2.36e−16、非ゼロ154）。上位集合の枝刈りは、全列挙して合法な15,781組の最適値と一致。

## 結果（固定仕事、72出力の公式＋独立一致）

| 腕 | 18件の絶対費用 | 前腕との勝・分・負 |
|--|--:|--:|
| 成長盤面 | 8,856,533,145 | — |
| 元A/Bの4台 | 8,685,718,849 | 18・0・0 |
| ペア再配線 | 8,680,890,758 | 2・16・0 |
| 4ポート | 8,678,842,906 | 2・16・0 |

4ポートはペア再配線比−2,047,852（−0.024%、最大改善除外−792,864）。成長盤面比ではなく同じ4台との比較では−6,875,943。大規模6件は元A/B、ペア、4ポートいずれも同点。自然0006は同じ起点で−1,254,988、自然0011は別の起点の候補を選び−792,864。61箇所の局所比較ではペア改良3、独立改良6、独立でしか改善しない箇所5。最終候補で実際に早期と合流後の出口を分けたのは2ケース。到達処理装置247は全腕で不変。

祖先等で除外した行先候補は4,040。残りの個別9,400本のうち、固定ベルトを避けるのは1,193本。個別に合法でも同時に選ぶと交差する組を除外した。型・割当てを固定して差を検出したが頻度と大きさが小さく、実戦の同時間へは投入しない。今後は配線編集をさらに増やすより、上流で異なる情報を作る構築自体を見直す。

## 再現

```bash
sha256sum -c SHA256SUMS
mkdir -p run bin official
curl -fsSL https://img.atcoder.jp/ahc051/jdd9gfQC.zip -o official/tools.zip
echo '7b6401fb897b9f6909934ebf41a802600c73c74c2cb8999d417fa00701daa054  official/tools.zip' | sha256sum -c
unzip -q official/tools.zip -d official
cargo build --locked --manifest-path official/tools/Cargo.toml --release --bin gen --bin vis
tar -xzf results/artefacts.tar.gz -C run
g++ -std=c++23 src/ports.cpp -o bin/ports
python3 src/verify_ports.py
python3 src/ports.py run/re-run run/mature18 run/natural run/large-nat
```

C++23一体版（研究用、旧の成長盤面と出力先を引数に渡す）:
```bash
{ printf '#define AHC051_OUTLETS_LIBRARY_ONLY\n'; cat src/incumbent.cpp; sed '/^#pragma once/d' src/majority_fit.hpp; sed -n '/^int main/!{ /^#define AHC051_OUTLETS_LIBRARY_ONLY$/d; /^#include "/d; p; }; /^int main/q' src/geometry2.cpp; sed -e '/^#define main /d' -e '/^#include "geometry2.cpp"$/d' -e '/^#undef main$/d' src/ports.cpp; } > run/ports-single.cpp
g++ -std=c++23 run/ports-single.cpp -o bin/ports-single
bin/ports-single run/mature18/natural.0006.warm.out run/check < run/natural/in/0006.txt
cmp run/check.ports.out run/ports-mature18/natural.0006.ports.out
```
