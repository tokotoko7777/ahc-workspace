# AHC048: 連続列への同配合の置換、独立48件を通過

**事前条件をすべて通過。正式2,000件・順位はまだ未評価。** 現在保存済みの
本番最良は116位相当。候補の変更は、既存が計算した同じ分数レシピを
[動く境目で描き直す](../ahc048-contiguous-dose-strip-fixed/)ことだけ。
追加のq、強化KD、前段の粗い配合、早期DP、折返し列は入れていない。
[細配合5腕](../ahc048-contiguous-dose-strip-timed/)と
[早期DPの独立判定](../ahc048-dose-residue-early-independent/)は不採用のまま。

公式gen新規48件は自然34・高D8・短T6。最初の生成時に7,433の既知seed
（本番、公刊番号、旧試験）を除外。同一2.4秒・CPU6・排他で独立3腕、
短Tは旧／置換それぞれ追加2実行。計168実行・重複を除く99出力全てで
公式Rustと独立採点が一致。影と置換の双方で、同一実行の新旧壁による
各引渡しのRGBを1e-10以内で照合。費用差は材料費だけ。最初の分数候補を
取得できた24件と取得できなかった24件は3腕で全ケース一致。

| 内訳 | 旧／同じ実行の描画前 | 同計算の影 | 置換 | 対旧 |
|---|---:|---:|---:|---|
| 自然34 | 5,120,847 | 5,121,935 | 5,026,713 | −1.838%、12勝22同 |
| 高D8 | 868,173 | 868,173 | 468,173 | −46.074%、8勝 |
| 短T6 | 1,468,176 | 1,469,522 | 1,468,176 | 6同 |
| 全48 | 7,457,196 | 7,459,630 | 6,963,062 | **−6.626%、20勝28同0敗** |

旧との差494,134は最大改善70,000を除いても424,134。影からは−6.657%、
22勝26同0敗、最大改善除外426,568。最終操作662,388→316,210
（−52.26%）、注入51,475→51,166。24の完了分数案を両壁で同一配合比較
すると、実際の出力採用とは別に、操作680,626→292,891（−56.97%）。
最大壁2.462428秒、再描画のみ最大1.149ms。15:05:16–15:12:03 JST。

短Tは各実行の分数構築なし・再描画0・生の整数、描画前最良、実出力が
すべてバイト一致。外部対照でも旧対置換は初回・3回中央値とも全6同点。
短Tの影で1件だけ別の整数出力が出た（+1,346）ため、別実行まで常に
同じになるとは言わない。反復数と時刻・ハッシュは原記録通り保存。
独立での採否通過は、公式順位の更新や実際の提出を意味しない。

## 再現

```bash
sha256sum -c SHA256SUMS
mkdir -p run stage bin official
curl -fsSL https://img.atcoder.jp/ahc048/lI5DXOAV.zip -o official/tools.zip
echo '109dae9526eb761204d32060e6c8ef791688809be9eea5d1d9821ff1e5c402eb  official/tools.zip' | sha256sum -c
unzip -q official/tools.zip -d official
cargo build --locked --manifest-path official/tools/Cargo.toml --release --bin gen --bin vis
tar -xzf results/inputs.tar.gz -C run
cp src/render_only.cpp run/
cp src/{render_holdout.py,render_gate.py,render_replay.py} stage/
cp protocol/RENDER_HOLDOUT_PROTOCOL.md stage/
grep -v '  bin/render_only$' protocol/render-holdout-frozen.sha256 | sha256sum -c -
g++ -std=c++23 run/render_only.cpp -o bin/render_only
flock -x /workspace/shared/ahc-matched-benchmark.lock taskset -c 6 \
  python3 -u src/render_holdout.py run/replay run/rendholdnat run/rendholdhigh12 \
  run/rendholdhigh20 run/rendholdshort4 run/rendholdshort9
python3 src/render_gate.py run/replay/score.tsv
python3 src/render_gate.py results/score.tsv
```

機械負荷により再走行の時刻・反復回数は変わる。最後のコマンドは元の
走行の採否を再生する。GNU C++23単体・コード内pragma O3。検証は
明示的に `render` モードを実行。生出力は別保管。

168回ぶんの生出力は別保管 `ahc048-contiguous-dose-strip-independent-raw.tar.gz`、SHA256 `a94936f4bd4a093e3cf524c66c44162540beda4fb8a7461dae65d6582855b9d2`。Gitには全件結果、事前基準、実行版と再現手順を収録。
