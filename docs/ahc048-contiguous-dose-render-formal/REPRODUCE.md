# AHC048 同配合再描画・本番比較の再現手順

比較結果の基準はコンテスト終了後の同一2,000ケース。提出行為やAtCoder
上での実行時間計測はしていない。アーカイブのユーザー全員に比較条件を
そろえる。旧公式検証はGit `764f372353bea98153b866ebebd608f6a5b07c4f`、
候補は同配合のみの独立48に通った [render_only.cpp](src/render_only.cpp)。
正式走行はこの単体ソースのバイナリを `render` モードで用いる。
旧と同条件の整数探索、実出力の旧配合、再描画以外の追加探索なし。
ソースのハッシュとコア条件は [protocol](protocol/RENDER_FORMAL_PROTOCOL.md)。

依存: Bash、GNU C++23、Python 3.10+、公式Rust gen/vis（cargo --locked）。
ネットワーク制限がある時は、下の4つの公式数値・ツールのみを別の許可済み
経路から同じファイル名で取得し、SHAを照合。解説・他人の提出コードは不要。

```bash
sha256sum -c SHA256SUMS
mkdir -p run/render-formal/{archive,old-ledger,cases} stage official bin
cp src/render_only.cpp run/
cp src/{render_formal_run.py,render_formal_audit.py,render_probe.py,replay_bits.py,render_rank_name_check.py} stage/
cp protocol/RENDER_FORMAL_PROTOCOL.md stage/
arch=run/render-formal/archive
curl -fsSLo "$arch/seeds" https://img.atcoder.jp/ahc048/seeds.txt
curl -fsSLo "$arch/inputs" https://img.atcoder.jp/ahc_standings/ahc048/input.csv
curl -fsSLo "$arch/scores" https://img.atcoder.jp/ahc_standings/ahc048/result.csv
curl -fsSLo "$arch/ranks" https://atcoder.jp/contests/ahc048/results/json
curl -fsSLo official/tools.zip https://img.atcoder.jp/ahc048/lI5DXOAV.zip
echo '109dae9526eb761204d32060e6c8ef791688809be9eea5d1d9821ff1e5c402eb  official/tools.zip' | sha256sum -c
unzip -q official/tools.zip -d official
cargo build --locked --manifest-path official/tools/Cargo.toml --release --bin gen --bin vis
ROOT="$(git rev-parse --show-toplevel)"
REF=764f372353bea98153b866ebebd608f6a5b07c4f
for name in $(tail -n +2 protocol/old-blob-manifest.tsv | cut -f1); do
  git -C "$ROOT" show "$REF:docs/ahc048-fractional-valves/audit/$name" >"run/render-formal/old-ledger/$name"
done
cp protocol/old-blob-manifest.tsv run/render-formal/
official/tools/target/release/gen "$arch/seeds" -v -d run/render-formal/cases >run/render-formal/gen-current.csv
python3 stage/render_formal_audit.py run/render-formal
python3 stage/render_rank_name_check.py "$arch" >run/render-formal/rank-name-check.json
g++ -std=c++23 run/render_only.cpp -o bin/render_only
```

`ROOT` は上のディレクトリから見た `ahc-workspace` のルート。古いコミットが
取れていなければ該当refを含む状態までfetchしてから数値のみ読む。
記録のバイナリと生成2,000の同一性は `render_formal_run.py` が実行前にも検証。
GCC/リンカ版が異なると同じソースでもバイナリのバイト列は変わり得るため、
異なるツールチェーンでの結果を元ログの置き換えに使わない。

```bash
tar -xzf results/probe-inputs.tar.gz -C run
flock -x /workspace/shared/ahc-matched-benchmark.lock bash -c '
  set -e
  taskset -c 6 python3 -u stage/render_probe.py run/probe-rep run/renderprobenat run/renderprobehi run/renderprobeshort
  python3 -u stage/render_formal_run.py run/render-formal run/formal-rep --cores 0,1,2,3,4,5,6
'
python3 stage/render_formal_audit.py run/render-formal --new run/formal-rep
```

既存の結果だけを再監査するなら、`results/worker-ledgers.tar.gz` を新しい
ディレクトリに展開し、`--new` にそのルートを指定する。実行・採点を
やり直さず、保存した事実から全参加者の丸め・分母・順位を計算する。
ローカルでの同時実行時の壁値は単独プローブに置き換えず、別々に読む。
