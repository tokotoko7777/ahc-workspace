# AHC023 V3: 公式2,000ケースで7位相当

公式と同じ入力、採点、整数集計で **1,744,660,975点**。直前のV1
1,698,134,600点・14位相当から **+46,526,375点**、2,000勝・同点0・
悪化0。最小改善は+10,675点。実際の本番首位 `sugim48` は
1,782,120,500点で **37,459,525点差**。この結果はローカル再採点、
未提出であり、公式順位表上の新記録ではない。

全2,000を公式採点器、独立Python、独立C++で合法確認。最大1.7863935秒、
中央値1.7109141秒、最大RSS19,044 KiB。時間はローカル同一ホストの
計測値であり、V1との速度比較ではない。同じ日付に収穫する作物の
全体在庫を厳密に割り当てながら、各月に通れる入口連結なマス集合を
探索する。狭い通路の判定を軽くし、1マスの年間カレンダーをまとめて
組み替える。その後は短い合法解の補修を行う。

## 外部の公式ファイルからローカル再現

1. [公式問題文とツール](https://atcoder.jp/contests/ahc023/tasks/asprocon10_a)
   のZIPを取得し、公式の `gen` と `vis` を `cargo build --release --locked`
   でビルドする。ZIPのSHA256を `PINS.json` と照合。
2. [本番のseed一覧](https://img.atcoder.jp/ahc023/seeds.txt) と
   [本番のケース別得点CSV](https://img.atcoder.jp/ahc_standings/ahc023/result.csv)
   を取得する。配布順のまま `gen --dir run/in seeds.txt`。
3. C++23で本体をビルド。最適化はソース内に適用済み。1ファイルのまま
   提出用にできる。他のヘッダや追加GCCオプションは不要。

```bash
mkdir -p run/cases
g++ -std=gnu++23 main.cpp -o run/solver
for f in run/in/*.txt; do
  name=${f##*/}; id=${name%.txt}
  mkdir -p "run/cases/$id"
  run/solver < "$f" > "run/cases/$id/out.txt"
done
python3 verify_scores.py --seeds seeds.txt --inputs run/in \
  --cases run/cases --score-csv result.csv --vis /path/to/tools/target/release/vis
g++ -std=gnu++23 verify_authentic_v3_independent.cpp -o run/independent_replay
run/independent_replay run > run/independent_scores.txt
python3 test_v3_checker_entrance.py --checker run/independent_replay \
  --vis /path/to/tools/target/release/vis
```

`verify_scores.py` は全入力の順序付きraw SHA256、公式とPythonの得点、
公式CSVで自分より厳密に上の人数+1を確認する。整数得点は `25×Σ(D−S+1)`。
優劣は最大化。同点は別集計する。探索を打ち切る時刻は計測環境に
依存するため、違うCPUや負荷では再実行得点も変わり得る。

独立監査で入口に隣接するマスも作付けできる公式仕様を扱う。
播種・収穫は入口を通れることが必要で、入口の未熟作物が塞いだ場合は
途中の仕事が成立しない。入口作付けと閉塞の対照4件は
`v3-entrance-audit-toys.json` に保存。過去のV1専用検査器の入口制約は
V3には適用しない。

完全なケース別得点・出力ダイジェストの証跡は別パック。元の入力本文、
出力本文、バイナリをこのGit用パックには含めない。集計は `SUMMARY.json`、
独立再検算は `INDEPENDENT_AUDIT.json`、出典と固定ハッシュは `PINS.json`。
