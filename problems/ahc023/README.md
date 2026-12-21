# AHC023: Crops on Grid

## 提出用コード

`main.cpp` は AHC023 の凍結版 V31。GNU C++23 の単一ファイルで、ライブラリの展開や追加の最適化オプションは不要。引数なしで標準入力から1盤を読み、計画を標準出力、診断を標準エラーに出す。

## 記録

| 比較対象 | 本番と同じ2,000盤の合計 |
|---|---:|
| V31、全件合法 | **1,790,261,075** |
| 本番首位 sugim48 | 1,782,120,500 |
| 同一マシン・同一条件で再実行した V3 | 1,748,655,425 |
| 保護した旧 V3 の記録 | 1,744,660,975 |

V31 は本番首位を **8,140,575点** 上回るローカル1位相当。同条件の V3 には **2,000勝0敗（+41,605,650点）**。公式 Rust 採点と独立な Python・C++ の合法性検査・得点が両版全ケースで一致した。V31 のローカル最長は1.807秒未満、最大 RSS は17,752 KiB。AtCoder へは未提出であり、実ジャッジ上の実行時間は未確認。

凍結後に別 seed で確認した64盤でも V3 に64勝0敗（+1,313,550点）。さらに過去に使った5,040 seed を除外した独立32盤でも32勝0敗（+653,875点、+2.352%）。いずれの群も調整には使用していない。

同一の収穫月の作物を区画間で融通し、連結を保ったまま複数マスの通路をまとめて移す。探索前半は通行が一部のマスに集中する状態にペナルティを加え、終盤は元の得点で探索する。頻繁に使う固定入口上界は通常日程61件で一度も打ち切れず、不採用。入口のすぐ近くを空け続ける制限が残るため、次に検討するなら月ごとに通路を開閉できるようにする。

## 再現

[公式問題文](https://atcoder.jp/contests/ahc023/tasks/asprocon10_a) のシステム採点は各盤の絶対スコアの合計。AC なら `25 × Σ(D−S+1)`、それ以外は0で、本番入力は公式ジェネレータで再生成した。首位は [公式得点CSV](https://img.atcoder.jp/ahc_standings/ahc023/result.csv) の909行について、非ACマーカー `-1` を0として2,000列を合計した最大値。[公式結果JSON](https://atcoder.jp/contests/ahc023/results/json) と対応する884人で順位を照合済み。CSV の列と個別 seed の対応は仮定せず、合計点で比較した。URLと SHA256 は [出典監査](verification/source-audit.json)、個別差は [本番2,000盤](verification/official-deltas.csv)・[未使用32盤](verification/deltas.csv) を参照。

リポジトリのルートで、[公式ツール ZIP](https://img.atcoder.jp/ahc023/asprocon10_5XtyY7PgVPtBANvV.zip) と [公式 seed](https://img.atcoder.jp/ahc023/seeds.txt) を用意して実行する。以下は64・32盤ではなく本番2,000盤を再実行する手順（1コアで約1時間）。CPUや負荷により探索回数・点数は変動する。

```bash
set -euo pipefail
repo=$PWD
work=$(mktemp -d)
cd "$work"
curl -fsSLo tools.zip https://img.atcoder.jp/ahc023/asprocon10_5XtyY7PgVPtBANvV.zip
curl -fsSLo seeds.txt https://img.atcoder.jp/ahc023/seeds.txt
sha256sum -c <<'SHA'
0934a5019b97236d97907347f3910feb4fe4bd7c77bf016c76b9f251da08f7e7  tools.zip
0c2ffe8037c0c232ed9775b89a892fc1f68709a1582c83fd6bb609244cefcf32  seeds.txt
SHA
unzip -q tools.zip
(cd tools && cargo build --release --locked)
tools/target/release/gen --dir in seeds.txt
g++ -std=gnu++23 "$repo/problems/ahc023/main.cpp" -o solver
mkdir out
for input in in/*.txt; do
  id=${input##*/}
  ./solver < "$input" > "out/$id" 2> "out/$id.stderr"
  tools/target/release/vis "$input" "out/$id"
done > scores.txt
awk '/^Score = [0-9]+$/ {n++; sum+=$3; if ($3 == 0) invalid++} END {
  printf "cases=%d total=%.0f zero=%d\n", n, sum, invalid
  if (n != 2000 || invalid) exit 1
}' scores.txt
```

未使用32盤を確認する場合は seed を [保存リスト](verification/seeds.txt) に替え、期待ケース数を32とする。提出用1ファイルのビルド・公式 vis スモークテストおよびリポジトリのテスト24件が通過。凍結ソース SHA256: `db8134009d42c7732c5c3b3d012d67a1bc5e938bbe76cda3ee75ff6c6ff08c58`。
