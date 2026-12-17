# 再現

GNU C++23、Python 3.10以上、公式AHC017のgen、LinuxのCPU固定を使う。コードの最適化はpragma。正式最良の単体ソースは [src/protected.cpp](src/protected.cpp)。このディレクトリには試験用の出力だけを渡し、正式2,000件は使わない。

```bash
sha256sum --quiet -c FILES.sha256
# 公式ツールのgenから先に8入力を生成する。前回の開発8件の種のみ。
prev=../ahc017-two-closure-envelope
path=/tmp/ahc017-shift
mkdir -p "$path"
python3 -B "$prev/cases.py" /path/to/gen "$path" "$prev" dev 8
cmp "$path/dev/manifest.json" inputs/dev-manifest.json
bash run_fixed.sh "$path/dev/in" inputs/start "$path/out" 0
```

再計測時はCPU番号・同時負荷を揃える。時間はコンパイラやCPUにも依存する。保存した初期出力・入力ハッシュ・同じ固定提案列で、各候補の出力と行動帳簿の一致を再検査できる。
