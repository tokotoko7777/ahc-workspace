# AHC048 q16固定比較

[結果と採否](FINAL_FIXED.md)／[ケース集計](results/cases.csv)／[次の中手数案（未実行）](NEXT_Q16_MEDIUM_TIME.md)。

保存済みの入力・出力・採点を再実行なしで読む：

```bash
sha256sum -c SHA256SUMS
tmp=$(mktemp -d)
for bundle in evidence/*.tar.gz; do tar -xzf "$bundle" -C "$tmp"; done
python3 -B audit_fixed_results.py "$tmp" > "$tmp/audited.log"
cmp independent-audit.log "$tmp/audited.log"
```

圧縮証拠は選定22入力・全出力・採点と、メタデータだけの選定台帳。選ばれなかった生成入力はソルバーに渡していない。正式順位・本番候補は変更していない。
