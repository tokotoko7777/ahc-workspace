# AHC059: 同じ階層の回収ブロックを部分集合DPで最適化する

[公式問題文](https://atcoder.jp/contests/ahc059/tasks/ahc059_a) · [読み物](../AHC_PLAYBOOK.md#ahc059-blocks) · [基準ソルバ](https://github.com/tokotoko7777/ahc-workspace/tree/905faa4a34b05a6b0d5ded139f08fd8414e366fd/problems/ahc059)

置く操作をしない解では、2枚のラベルが合法な入れ子を作る。各回収ブロックをひとつの節とすると、同じ親の連続する4〜6節を選び、各節の中を変えずに、順と向きだけを変える。状態は使用済みマスク・末尾の節・向き。始点・終点との接続も含め、終端で後続がなければ加算0。時間は `O(k²2^k)`、メモリ `O(k2^k)`（最大8節までの単体テストを含む）。

| 公式生成 | 基準移動数 | 2塊交換 | 部分集合DP | DPの試行窓数 |
| --- | ---: | ---: | ---: | ---: |
| 開発28件（59011800〜59011827） | 35,283 | 35,283 | 35,283 | 76 |
| 未使用48件（59011828〜59011875） | 59,428 | 59,428 | 59,428 | 98 |

短縮は両方式とも0。未使用48件のうち12件は対象窓なし、最多でも9窓で、
全ケースで同じ候補窓を調べ終えた。得点合計はそれぞれ423,917 / 727,772（3方式同じ）。
最大は基準1569.908 ms、仕上げ2塊12.109 ms・DP21.448 ms（いずれもプロセス起動込み）。
今の4〜6塊の仕上げは採用しない。次は3塊を含めるか、離れた同階層ブロックを扱える窓を組む。
[ケース別の比較](results.csv)。

合成300窓の接続コストの合計は10,453→8,945。DPが169勝・131分。
6塊以下の215窓は順列・向きの全列挙と一致。
`test.cpp` に20手対15手の3塊の固定例と乱数再現を含む。
この合成の改善を、盤面全体の移動数や得点の改善としては数えない。

各ケースで基準を**一度だけ**実行し、独立リプレイでカードを拾った順番を復元。その同じ列を双方の仕上げに入力する。初回の予備試行では時間打ち切りの基準を各腕で実行したため、比較前の列が揃わず採用しなかった。対照は候補窓内で1塊反転と2塊交換（両方の向き込み）を厳密な改善がなくなるまで反復、試作は部分集合DP。いずれも同じ候補生成、最大18 msの仕上げ予算（候補が尽きたら早く終了）。全結果は、操作上限・移動・カード回収とスタックを独立リプレイし、公式Web版Wasmで照合した。実測は別プロセスの起動も含み、本番提出版の計測や本番順位との比較ではない。

## 再現

作業ブランチのルートで実行する。仕上げ腕は盤面に続けて回収マス列を入力する実験用であり、AtCoderにはそのまま提出しない。

```sh
set -eu
d=$(mktemp -d)
p="$PWD/docs/ahc059-exact-blocks"
git clone --single-branch --branch codex/ahc059-balanced-block-relocation-20261121 \
  https://github.com/tokotoko7777/ahc-workspace.git "$d/base"
git -C "$d/base" checkout --detach 905faa4a34b05a6b0d5ded139f08fd8414e366fd
cd "$d/base"
python3 scripts/bundle.py problems/ahc059/main.cpp -o "$d/base.cpp"
cd "$d"
python3 "$p/inject.py" base.cpp "$p/polish.hpp" > variant.cpp
for m in 0 1 2; do
  g++ -std=c++23 -DAHC059_POLISH_MODE="$m" variant.cpp -o "arm$m"
done
g++ -std=c++23 -Wno-return-type -I "$d" "$p/test.cpp" -o test
./test
curl -fsSL https://img.atcoder.jp/ahc059/b8ckwh7N.js -o official.mjs
curl -fsSL https://img.atcoder.jp/ahc059/b8ckwh7N_bg.wasm -o official.wasm
node "$p/bench.mjs" official.mjs official.wasm arm0 arm1 arm2 > results.csv
```

この記録は GCC14.2 / Node24.24、CPU 8 に固定して直列計測。
基準には元の時間打ち切りがあるので、別の機械で回収列・点数が完全一致するとは限らない。
JS / Wasm SHA-256:
`11f17aae6b9f00efffd17a8623cbe28b3f018060497b4dc31b30d19b42690101` /
`9ffb0fa8ed4198863728808923b1546a92d02fa80ab7237103a4c8cff6b2fc5b`。
