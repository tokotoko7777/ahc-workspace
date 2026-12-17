# AHC051: 共通出口A/Bを持つ3台の条件別分別

**不採用。** 既存の本番同一2,000件は **515,283,410,018（76位相当）**、首位eijirou **1,721,504,233,142**（標準1,183人の公開ケース別基準）。[既存凍結版](https://github.com/tokotoko7777/ahc-workspace/tree/research/ahc-playbook/docs/ahc051-dag-augmentation) / [公式問題](https://atcoder.jp/contests/ahc051/tasks/ahc051_a)。今回の固定仕事で正式入力は使っていない。

## 何を改めたか

通常の4台は最初に2枝へ分け、同点相当の経路だけ第4台へ集める。別案は第4台を置かず、**入口の左/右を別々の型で仕分けて、どちらもA/Bへ送る**。種類別にAへ到着する確率は `q0*q1+(1−q0)*q2`。根の型を固定すると残りの型は `F(V_A−V_B)q0`、`F(V_A−V_B)(1−q0)` の2つの独立線形最大化。根の向きを反転した場合は左右の型を交換すればよい。500小問題を3型と向きの全列挙と照合し、最大差8.89e−16。

両案とも元のA/Bを固定し、同じ起点で試した。旧のvの出口2本だけを取り除き、3台案では新6本を残っている旧の全ベルトと照合し、さらに新6本同士も全対を検査する。共通端点を持つ2辺だけを例外にし、例えば左→Aと右→Bに共通点があることは、両出口番号が共通だからという理由では許さない。元の子A/Bからvへ戻れず、追加場所へ旧ベルトが入らないのでDAGが保たれる。候補の座標は近傍から最大24個（4台は各役割12）であり、合法配置を見つけられなかった例は全配置についての不可能証明ではない。

## 公式gen自然12・大規模6の成長済み固定盤面

| 比較 | 3台 | 4台の混合型 |
|---|---:|---:|
| 同じ324起点中、合法な配置が見つかった | 40 | 157 |
| そのうち固定割当ての絶対費用が改善 | 33 | 157 |
| 片方の方式のみに合法な配置 | 2 | 119 |
| 両方合法な38箇所の勝・分・負 | 0・0・38 | 38・0・0 |
| 同じ38箇所の正着確率和の利得 | 0.588711 | 4.025335 |
| 最終の18件合計費用 | 8,834,785,202 | 8,685,718,849 |

旧の固定成長盤面は8,856,533,145。3台はこれを14件改善したが、4台よりは全18件で高費用（合計＋149,066,353）。3台・4台のどちらか良い方を採っても4台単独に1件も上乗せなし、到達処理場所の計247も同じ。3台では各々のサイトが旧ベルトとの単独判定を通っても、組にすると22,826中22,786が新ベルト同士で交差した。機器1台を減らせば配置が容易になるという仮説に反する。幾何チェックは計112.5ms対252.6ms、型評価8.6ms対171.8msで3台の処理は軽いが、固定仕事での診断であり同時間の採否には使わない。

全72出力は公式Rustと独立有理数＋整数幾何の採点で一致。これら18件は以前の混合型開発に使われた入力の再検査で、独立保留ではない。今回の不採用案を正式枝へ組み込まない。

## 次の案を区別

4台の型だけでも、3台へ縮めるだけでもなく、早い段階でA/Bへ確定した流れと、再合流を経由してA/Bになった流れが、**異なる行き先を持てる**案。4つの質量は、`F*q0*q1`、`F*(1-q0)*(1-q2)`、`F*(q0*(1-q1)+(1-q0)*q2)*q3`、最後の式で`q3`を`1-q3`に置き換えたもの。各出口の下流値を別に選ぶと、それまで同じA/Bに束ねて捨てた区別を後段に伝えられる。端点が根や追加台へ戻らず、変更しない枝に触れず、全組の幾何が通る場合だけ使用可。共通A/Bの4台との同じ種類・同じ配置・固定割当て差分から測る。未着手。

## 再現

```bash
sha256sum -c SHA256SUMS
mkdir -p run bin official
curl -fsSL https://img.atcoder.jp/ahc051/jdd9gfQC.zip -o official/tools.zip
echo '7b6401fb897b9f6909934ebf41a802600c73c74c2cb8999d417fa00701daa054  official/tools.zip' | sha256sum -c
unzip -q official/tools.zip -d official
cargo build --locked --manifest-path official/tools/Cargo.toml --release --bin gen --bin vis
tar -xzf results/artefacts.tar.gz -C run
g++ -std=c++23 src/adaptive.cpp -o bin/adaptive
bin/adaptive unit
python3 src/verify_adaptive.py
python3 src/adaptive.py run/re-run run/mature18 run/natural run/large-nat
```

C++23一体ビルド（実験用の盤面スナップショットと出力先を引数に渡す）:
```bash
{ printf '#define AHC051_OUTLETS_LIBRARY_ONLY\n'; cat src/incumbent.cpp; sed '/^#pragma once/d' src/majority_fit.hpp; sed -n '/^int main/!{ /^#define AHC051_OUTLETS_LIBRARY_ONLY$/d; /^#include "/d; p; }; /^int main/q' src/geometry2.cpp; sed -e '/^#define main /d' -e '/^#include "geometry2.cpp"$/d' -e '/^#undef main$/d' src/adaptive.cpp; } > run/adaptive-single.cpp
g++ -std=c++23 run/adaptive-single.cpp -o bin/adaptive-single
bin/adaptive-single run/mature18/natural.0005.warm.out run/check < run/natural/in/0005.txt
cmp run/check.union.out run/adaptive-mature18/natural.0005.union.out
```
