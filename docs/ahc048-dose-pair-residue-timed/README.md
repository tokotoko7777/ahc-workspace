# AHC048: 材料費を含む分数DP、同じ2.4秒の新規開発18件

**事前の開発条件を通過。独立保留と本番2,000件はまだ未実施。116位相当を維持。** [既存凍結版・本番比較](https://github.com/tokotoko7777/ahc-workspace/tree/research/ahc-playbook/docs/ahc048-fractional-valves) 234,169,781,763、首位montplusa 1,129,730,769,846、差895,560,988,083。新候補を外部に提出していない。[公式問題](https://atcoder.jp/contests/ahc048/tasks/ahc048_a)。

## 同じ上限・同じ物差し

新規公式gen、自然12、高D3（K12/T64,000/D2,400）、分数案を使わない短T3（K6/T4,000/D1,500）。全18件を集計し、配布・既開発・正式seedとの重複を除外。CPU6固定・共有排他 14:17:46–14:19:59 JST、各ケースで腕順を回転と反転。GNU C++23単体、総時間上限2,400ms。全腕で最初の分数レシピ作成を同じ255ms以内で行う。分数案を作れた場合だけ候補と影は末尾50msをDPに確保し、閾値に近付いたらペア間で打ち切る。分数案が作れない場合は3腕とも2,400msを従来の探索へ使う。整数版・元の分数案は保持し、実際の絶対費用が厳密に低い場合だけDPの結果を採用。影は同じ計算をして捨てる。事前記録 `TIMED_PROTOCOL.md` SHA256 `2389e98e04ed704dca08538fdc3b5caaa896fb0b0a3e985657d4da1813bc3806`。

| 18件 | 絶対費用 | 注入 | 操作 | 材料費 | 誤差費用 | 最大実行時間 |
|--|--:|--:|--:|--:|--:|--:|
| 強い旧 | 2,969,338 | 18,810 | 244,288 | 285,227 | 2,684,093 | 2.384984秒 |
| 計算だけの影 | 2,969,338 | 18,810 | 244,288 | 285,227 | 2,684,093 | 2.384734秒 |
| 2色の材料込みDP | 2,924,141 | 18,791 | 243,975 | 236,867 | 2,687,256 | 2.390565秒 |

両対照に−45,197（−1.522%、6勝12分0敗）、最大改善を除いて−27,011。自然だけでも2,211,750→2,189,276（−1.016%、3勝9分）、最大改善除外−4,288。高D3は246,032→223,309（−9.236%、全勝）。短T3は511,556で全腕バイト同一。全体でも強い旧と影は18件すべて出力バイト一致、候補で変わったのは最終的にDPを採用した6件だけ。支払う材料費は48,360減り、色誤差費用は3,163増えた。注入19、操作313を減らした。最大の個別悪化は0。54出力すべて公式Rustと独立ビット集合再生の費用・操作合法性が一致。事前の同時間開発条件を満たしたが、本番相対点への改善は未判定。

## 再現

単体ソース `src/timed_solver.cpp` SHA256 `0cc059d5ad6eea7b74817588c820f529579260f238da452268449fa34fa67dfb`。GNU C++23、コード内にO3。無引数は強い旧。保存済み出力は同じ入力で再採点できる。壁時計で探索を止めるため、別の機械上の再実行ではバイトが変動することがある。

```bash
sha256sum -c SHA256SUMS
mkdir -p run bin official
curl -fsSL https://img.atcoder.jp/ahc048/lI5DXOAV.zip -o official/tools.zip
echo '109dae9526eb761204d32060e6c8ef791688809be9eea5d1d9821ff1e5c402eb  official/tools.zip' | sha256sum -c
unzip -q official/tools.zip -d official
cargo build --locked --manifest-path official/tools/Cargo.toml --release --bin gen --bin vis
tar -xzf results/artefacts.tar.gz -C run
g++ -std=c++23 src/timed_solver.cpp -o bin/timed_solver
python3 src/verify_timed.py
flock -x /workspace/shared/ahc-matched-benchmark.lock taskset -c 6 python3 src/timed.py run/re-run run/time-nat run/time-high run/time-no
```

### 生出力の別保管
全件生出力をまとめた別保管ファイルは `ahc048-dose-pair-residue-timed-20261217.tar.gz`、SHA256 `69b4e68e4cf464c8bfdbff5f4ae5fd6b75add636e0a709b110bdecb14e8ccf2b`。Gitには実装、設定、全件明細、元のファイル一覧とハッシュを収録。ログ再照合の再現時に、別保管ファイルを `results/artefacts.tar.gz` として配置する。
