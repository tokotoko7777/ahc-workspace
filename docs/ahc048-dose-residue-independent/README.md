# AHC048: 2色分数DPの独立48件

**事前ゲート不通過。本番同一2,000件を開かず、116位相当を維持。** [既存正式](https://github.com/tokotoko7777/ahc-workspace/tree/research/ahc-playbook/docs/ahc048-fractional-valves) 234,169,781,763、首位montplusa 1,129,730,769,846、差895,560,988,083。[公式問題](https://atcoder.jp/contests/ahc048/tasks/ahc048_a)。候補ソース SHA256 `0cc059d5ad6eea7b74817588c820f529579260f238da452268449fa34fa67dfb`、実行ファイル `5e25dbd8f7538b6e03e0c72b8c380a8cd4597ea721fde1e5d38c819f2cbdfba8` は開発18件から同じ。条件・全seed・同じソースのハッシュを14:21:49 JSTに凍結。[事前条件](HOLDOUT_PROTOCOL.md) SHA256 `bd681282cb750ad62699be326d11e90a2ee30d72e3770f5fa9145b2a0a893188`。

公式genの自然36、高D6、短T6。公開分配・既使用・本番の7,256既知seedを最初に除外。3腕同じ総時間2,400ms、同じCPU6、ケース順と腕順を釣り合わせ、共有排他14:22:01–14:27:55 JST。候補と影は分数案ができた場合だけ最後50msに同じDPを追加し、影は結果を破棄。整数込みの全入力を分母に含めた。

| 絶対費用（下が良い） | 強い旧 | 計算だけの影 | 材料込みDP |
|--|--:|--:|--:|
| 全48 | 8,602,789 | 8,540,388 | 8,440,818 |
| 自然36 | 6,346,097 | 6,345,142 | 6,299,808 |
| 高D6 | 699,707 | 638,261 | 572,787 |
| 短T / 分数なし6 | 1,556,985 | 1,556,985 | 1,568,223 |

- 全48: 旧比−1.883%（15勝32同1敗）、最大改善除外−81,818。影比−1.166%（14勝33同1敗）、最大改善除外−80,863。
- 自然36: 旧／影比−0.729%／−0.714%。両者に無敗、最大改善除外−33,215／−32,260。
- 高D6: 両対照に全勝（旧比−18.139%、影比−10.258%）。旧1例が初期分数案を作れなかったため、影との差の方がDPAだけの寄与を読むのに適する。
- 短T6: 両対照比+0.722%、1敗5同。唯一の悪化は `held-short4.0002`、332,252→343,490（+11,238、+3.382%）。**短T+0.2%上限・個別+3%上限の2条件が両対照で不通過**。

全144出力は公式Rustと独立ビット集合再生で一致。操作制限違反なし、最大壁2.405103秒、事前2.55秒以内。全体の注入は52,586→52,574、材料費804,483→788,403、誤差費用7,798,258→7,652,367。操作数は532,039→555,422（高Dで整数から分数に切り替わったことを含む）。影→候補だけでは実際の注入52,613→52,574、材料費903,555→788,403、誤差費用7,636,785→7,652,367。採用14件。

短Tの悪化例は仕様上分数案を開始せず、ログも全腕DP0。実行コードではこの場合すべて同じ時間上限と整数手順なので、壁時計による探索の揺れという仮説と整合するが、**原因は未確定**。除外・結果を見た後の閾値変更・再実行による選別はしていない。初期分数案の有無に差があった高D例も事前通り集計。次は同一候補列・同一反復数で整数結果が完全一致することを固定仕事で検証し、同一実行で整数incumbent・反復数・打切り理由を記録して、同時間の実力・計算の揺れ・分数DPの効果を別に測る。今回の独立seedは再調整・次の採用判定に使わない。

## 再現

```bash
sha256sum -c SHA256SUMS
mkdir -p run bin official
curl -fsSL https://img.atcoder.jp/ahc048/lI5DXOAV.zip -o official/tools.zip
echo '109dae9526eb761204d32060e6c8ef791688809be9eea5d1d9821ff1e5c402eb  official/tools.zip' | sha256sum -c
unzip -q official/tools.zip -d official
cargo build --locked --manifest-path official/tools/Cargo.toml --release --bin gen --bin vis
tar -xzf results/artefacts.tar.gz -C run
g++ -std=c++23 src/timed_solver.cpp -o bin/timed_solver
python3 src/verify_independent.py
python3 src/held_gate.py results/held48.tsv --protocol HOLDOUT_PROTOCOL.md
flock -x /workspace/shared/ahc-matched-benchmark.lock taskset -c 6 python3 src/timed.py run/re-run run/held-nat run/held-exp12 run/held-exp20 run/held-short4 run/held-short12
```

同じ入力で再採点するときは保存済み出力を使う。時間再実行の出力バイトは揺れ得る。入力条件・seed・SHAと一体の凍結ソースが `held-frozen.sha256`、全明細と事前ゲートの項目別結果は `results/` に収録。

### 生出力の別保管
144件の入力・出力アーカイブは `ahc048-dose-residue-independent-20261217.tar.gz`、SHA256 `8d3c314be024cb21707c77dc54b0bc7e9ab8fb3886456f6f7c5fb1453f250c17`。このGit版には明細と判定、再現コード、元の全点SHA一覧。生出力再照合時には別保管ファイルを `results/artefacts.tar.gz` に置く。
