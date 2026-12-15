# 公式入力と1000組のインタラクション

- [公式問題](https://atcoder.jp/contests/ahc069/tasks/ahc069_a)／[公式質問回答](https://atcoder.jp/contests/ahc069/clarifications)。2秒・1024MiB、正式2,000ケース。絶対点は全退園後の `max(使用料−費用,0)`。使用料のコンパクト度は滞在中の最悪の周長で決まる。同時移動は全員いったん場所を空けてから置き直す。絶対点が大きいほど良い。
- [公式本番seed](https://img.atcoder.jp/ahc069/seeds.txt)／[ケース対応表](https://img.atcoder.jp/ahc_standings/ahc069/input.csv)／[ケース別結果](https://img.atcoder.jp/ahc_standings/ahc069/result.csv) のSHA-256はすべて公式アーカイブの既知値と同じ。seedと0000〜1999のファイル名の順序、費用係数R、池の種の個数と追加された池の個数を照合した。公式ジェネレータにメタデータ一行だけstderrへ出す私的コピーを作り、未変更版との入力バイトが全2,000件同じであることを確認。
- [公式ツール](https://img.atcoder.jp/ahc069/AdcJXWH4.zip) のSHA-256は `4a602b749a31f570f797c4b454479c7b9a6e31b25714a83ef7b05cbb287c1069`。
- [公式順位結果JSON](https://atcoder.jp/contests/ahc069/results/json) と採点CSVの1位は `asi1024`、公式アーカイブを再構築すると **1,981,252,894,878**。1,128人のケース別絶対点から各最大を求める。候補が更新したケースがある場合は、その基準を候補・過去1位・全参加者で揃えて全員分再計算する。 `floor((2*10^9*raw+max)/(2*max))` を各ケースで適用し、合計する。
- 候補は公式テスターからの各到着入力を1件ずつ読んで回答した。まだ到着していない組の情報は探索・採否判断に渡さない。対照の成績は1,000件のインタラクションを同じ公式方式で測った。AtCoderへの提出や、他人の提出コード・解説の閲覧はしていない。

## 正式再現コマンド

```sh
curl -L https://img.atcoder.jp/ahc069/AdcJXWH4.zip -o official.zip
unzip -q official.zip -d official
cp -r official/tools traced
python3 instrument_generator.py traced
(cd official/tools && cargo build --release --locked --bin gen --bin tester)
(cd traced && cargo build --release --locked --bin gen)
curl -L https://img.atcoder.jp/ahc069/seeds.txt -o official-seeds.txt
curl -L https://img.atcoder.jp/ahc_standings/ahc069/input.csv -o official-input.csv
curl -L https://img.atcoder.jp/ahc_standings/ahc069/result.csv -o official-score.csv
curl -L https://atcoder.jp/contests/ahc069/results/json -o official-rank.json
g++ -std=c++23 candidate.cpp -o candidate
g++ -std=c++23 replay_fast.cpp -o replay_fast
python3 official.py official-seeds.txt official-input.csv official-score.csv official-rank.json \
  official/tools/target/release/gen traced/target/release/gen official/tools/target/release/tester \
  ./candidate ./candidate.cpp ./replay_fast exact \
  --freeze b68744a057d0b32b35a3b60760e4ea4d675a7137c068a68d46902330697b5f34 --cpus 0,1,2,3,4,5,6
```

可能なCPU番号へ変える。各CPUの完了ケースは中間CSVに保存し、ハッシュが同じ実験は再開できる。公開パックには、合法性・整数計算・凍結SHAを検査するコードとケース別結果を保存し、公式入力や参加者全得点表は再配布しない。

## 第2周の同一ケース比較

上部は前回の公式監査。新しい凍結版と強化した対照は [FREEZE.md](FREEZE.md)。元の公式種から通常の公式生成器で2,000件を再生成し、前回のファイル別SHA-256、連結SHA-256、R、独立に数えた池数を比較する。前回はメタデータを出す私的コピーとも全件バイト一致済み。今回も1件ずつ渡す公式testerを用い、候補だけでなく強い無予測2組・同じ退園予測の2組も各2,000件実行。前回の検証列も同じ比較に入れる。候補を増やしてケース最大が変わった場合、公式の絶対点表の1,128人全員を含めて同じ最大で整数丸めし直す。

今回の[順位JSON](https://atcoder.jp/contests/ahc069/results/json) SHA-256は 7a9300335d1f27b3d2af0e4613b8c5b24df8874b1e272654fdd2a828e5429a1b、入力2,000を公式順に連結したSHA-256は cce9d846da87e93ed2ec1a934b4abdb47c2d8dad437e4fb7f53db99124e2f4c4。再現は README の reproduce.sh。公開パックは前回と今回の自分の採点・ケースハッシュ、出典、再生器であり、公式入力本体や参加者全得点表は含まない。
