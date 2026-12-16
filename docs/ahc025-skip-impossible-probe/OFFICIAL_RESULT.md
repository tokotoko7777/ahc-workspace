# AHC025 正式の同一5,000件：11位相当 → 10位相当

更新を確認。 AtCoderへの実際の提出ではなく、公式公表された同じ5,000入力と当時の実採点行列での比較。[公式問題](https://atcoder.jp/contests/ahc025/tasks/ahc025_a)・[公式資料と出典](OFFICIAL_EVIDENCE.md)。当時公開された1,085人内で eijirou の **492,832,027,444** 点を正確に復元後、旧/新をそれぞれ片方ずつ同じ1,086人の順位に加えて比較した。各ケース丸め、同順位人数の1/2も同じ。

| 項目 | 旧11位相当版 | 中Q・小Dの厳密省略版 |
|---|---:|---:|
| 仮想順位点 | 483,411,188,080 | **484,175,230,450** |
| 仮想順位 | 11 | **10** |
| 共通順位の首位 eijirou | 492,735,451,368 | 492,733,839,949 |
| 首位との差 | 9,324,263,288 | **8,558,609,499** |
| 絶対点の和（小さいほどよい） | 1,614,504,447 | 1,604,112,484 |

旧からの順位点差 +764,042,370。全5,000の絶対点 **539改善 / 4,089同点 / 372悪化**。うち変更対象は1,027件、対象外の**3,973件すべての対話が旧版とバイト同一**（高Qは2,072件すべて一致）。旧版自体も前の凍結版の対話SHAに全件一致。対象のケース比幾何平均は0.8685、順位点の最大改善1ケースを外した差でも+742,449,369。最も悪化した1件の絶対値は108,334→448,926で、厳密な遷移であっても旧版に全ケース勝つわけではない。

## 保留ゲートで確認したこと

- 未使用自然150件と強制形状120件のうち対象合計100件で絶対9,449,984→8,959,997、48改善・8同点・44悪化、ケース比の幾何平均0.8951。最大改善の1件を外すと0.9418、絶対和差-178,719。
- 同じQと1,320ms上限の旧探索増量比では絶対-43,210、ケース比の幾何平均0.7689（最大改善を除くと0.8144）。増量対照との絶対和だけで最大改善を外すと+264,390であり、絶対和の優位は弱い。中央値・勝敗・ケース比も併記して採否を判断した。自然150件と強制120件の対象外170件の対話は完全一致。
- 高Qガード36件も旧版対話に完全一致、最大1.3347秒。独立ライブの開発24件×2を公式対話と照合。開発96件の移動デバッグ検査では1,334採用を真の二乗和で検査し、すべて厳密改善。真正5,000×2の公式Rust・独立整数採点も全件一致。
- GNU C++23単体、ファイル内O3。真正の最大1.3335秒、中央値0.1160秒。負荷の異なる測定を高速化の根拠にしない。大きめの8件の別ピークRSS標本は8,064KiB（testerおよびsolverの最大単一プロセス）。

## 再現

凍結source SHA-256: `77f0f12b7151c001d51f155fa690518385239529ba6c97fb3d5224c9fa6fef1f`。凍結binary SHA-256: `4ee20356deee36eba56fde4d3a8709aed31b3c9e648ce474d217996ba07f2c79`。検証条件は `frozen_scope.json` と `formal_freeze.json`。以下の比較に使う資料の公開URLと元ファイルSHAは [OFFICIAL_EVIDENCE.md](OFFICIAL_EVIDENCE.md)。Rustテスタ／genバイナリのSHAとGCCは `TOOLCHAIN.json`。

```bash
# 配布された公式Rustツールを cargo build --release --locked --bin gen --bin tester で構築
"$OFFICIAL_TOOLS"/target/release/gen "$ARCHIVE"/seeds --dir "$ORIGINAL_INPUTS"
g++ -std=gnu++23 incumbent.cpp -o incumbent
g++ -std=gnu++23 candidate.cpp -o candidate
python3 -B formal_shards.py "$OFFICIAL_TOOLS" "$ORIGINAL_INPUTS" formal_inputs.csv ./incumbent ./candidate formal_freeze.json official-raw --jobs 1
python3 -B audit_lowmid.py "$ARCHIVE" "$ORIGINAL_INPUTS" "$PREVIOUS_11EQUIVALENT_CASES" official-raw official-audit
python3 -B audit_reference.py "$ARCHIVE"/scores official-audit
python3 -B formal_diagnostics.py official-audit official-diagnostics.json
```

再開する場合は同じ凍結バイナリと同じマニフェストを使用。別ビルドはパスの埋込み等でバイナリSHAが変わることがある。元バイナリは検証パックに保存している。全5,000件は `cases/`。構造上の失敗、追試の対象と提案は [DEV_STATUS.md](DEV_STATUS.md) / [NEXT_EXPERIMENT.md](NEXT_EXPERIMENT.md)。
