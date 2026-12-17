# AHC048: 同色の連続列で、壁の境目だけを動かす

**配合・分数解像度を固定した構造検証**。本番116位相当は変更していない。
[早期剰余DPの独立試験](../ahc048-dose-residue-early-independent/)は不採用のまま。
物理盤面と配合の探索を分ける。同じ配合を作るのに粒ごとに弁を開閉する代わりに、
空の左側は集約路へ開けたまま、手前の境目だけを動かす。払出し直後に
列全体が空なら、固定入口を閉じ、直接1gを補充。予備タンクは要らない。
[図・もとの解との比較の証明](METHOD.md)と[次の配合計画](NEXT.md)。

| 配合・対象・qを全て固定した描画 | 操作数 | 旧比 | 注入数 | 絶対費用 |
|---|---:|---:|---:|---:|
| 旧：個別の弁 | 374,841 | なし | 20,334 | 10,581,880 |
| 連続に切り出し、予備タンクあり | 311,404 | −16.92% | 20,334 | 10,581,880 |
| 直接1g補充、区間ごとに接続・切離し（2配置で同結果） | 278,858 | −25.61% | 20,088 | 10,194,079 |
| 空の区間は接続のまま、境界だけ移動（2配置で同結果） | 175,592 | **−53.16%** | 20,088 | 10,194,079 |

公式gen新規20件（自然8・高D6・短T6）。操作数で全20改善、ケースごと
974〜23,941削減。自然−51.14%、高D−58.26%、短T−38.18%。予備タンク
付きだけだと4操作増えるケースもあった。色誤差は全120出力同一。絶対費用
差は不要になった246gの予備在庫だけ（−387,801、−3.66%）。壁操作だけは
334,507→135,504（−59.49%）。**固定した分数レシピの比較であり、
現行の強い整数解とのスコア比較、C++の同時間実力、順位の検証ではない。**
短Tでは旧の弱い純色代用もそのまま固定したので、浮いた操作の使い道は未測定。

- q=2..10の全4,347通りの3回分を列挙。残量制約で2,640を除き、合法1,707計画×6描画の30,726回の払出しを整数有理数で独立再生。どの画素を通じて混ざるか、各色の正確な1g内訳、注入容量、全色保存、集約路の終了時乾燥を検査。動く境目の腕では、終端の各列の解放・切断の位置と純色の密度も確認。
- 新規盤面容量用の2件は、旧の5行配置に物理的に入らない。K20/q9・10帯で7,980操作/1,000注入、K13/q15・13帯で7,991操作/1,001注入。1,000回全て合法。固定の3色周期配合で**容量だけ**を示すもので、点を狙った出力ではない。
- 120＋容量2の全出力が公式Rustと独立bitset再生で一致。公式2,000の入力は使用していない。
- 汎用候補 `src/batch_lane.hpp`：固定容量の回分在庫をまたがない消費の開始・終了・次残量。描画の手数を計算する `src/strip48.hpp` で使用。120万提案（合法167,024）を愚直な在庫カウントと照合。盤面固有の処理は汎用部品と分けた。

## 再現

```bash
sha256sum -c SHA256SUMS
mkdir -p run stage bin official
curl -fsSL https://img.atcoder.jp/ahc048/lI5DXOAV.zip -o official/tools.zip
echo '109dae9526eb761204d32060e6c8ef791688809be9eea5d1d9821ff1e5c402eb  official/tools.zip' | sha256sum -c
unzip -q official/tools.zip -d official
cargo build --locked --manifest-path official/tools/Cargo.toml --release --bin gen --bin vis
tar -xzf results/inputs.tar.gz -C run
cp src/early_solver.cpp run/
cp src/{strip48.hpp,batch_lane.hpp,check_strip.py,check_strip_capacity.py,strip_fixed.cpp,strip_capacity.cpp,unit_strip.cpp,test_batch_lane.cpp} stage/
cp protocol/STRIP_FIXED_PROTOCOL.md stage/
sha256sum -c protocol/strip-frozen.sha256
g++ -std=c++23 src/test_batch_lane.cpp -o bin/test_batch_lane
g++ -std=c++23 src/unit_strip.cpp -o bin/unit_strip
g++ -std=c++23 src/strip_fixed.cpp -o bin/strip_fixed
g++ -std=c++23 src/strip_capacity.cpp -o bin/strip_capacity
bin/test_batch_lane && bin/unit_strip
python3 src/check_strip.py run/replay run/strip-natural run/strip-high12 run/strip-high20 run/strip-short4 run/strip-short12
python3 src/check_strip_capacity.py run/replay-cap run/strip-cap9 run/strip-cap15
python3 src/aggregate_strip.py run/replay/score.tsv
```

追加パッケージ不要。固定C++の単体試験はBoostでなく、標準整数＋
GCC `__int128` のオーバーフロー確認付き有理数。生の盤面・操作は別保管。

生の全出力は別保管 `ahc048-contiguous-dose-strip-fixed-raw.tar.gz`、SHA256 `6356bb60e9a94c91905eb0fc32d337a2621e08b051256febff6d302894b34018`。Gitにはソース・全件の明細・式・検証を収録。
