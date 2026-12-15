# 公式本番への再現

- [公式問題](https://atcoder.jp/contests/ahc066/tasks/ahc066_a) と [質問回答](https://atcoder.jp/contests/ahc066/clarifications)。制限2秒・1024 MiB。完全搬出なら絶対点（小さいほど良い）は押したボタン数。不完全なら `T*(M-V)`。出力長の上限とマクロ展開後の基本操作上限は別に検証した。
- 公式最終の2,000ケースは [seed](https://img.atcoder.jp/ahc066/seeds.txt) と [入力属性](https://img.atcoder.jp/ahc_standings/ahc066/input.csv) で同定した。掲載SHA-256と完全一致し、公式生成器の出力N/M/Tを全件確認。各ケースの壁抽選数Wも、公式生成器の私的コピーにデバッグ出力を1行だけ入れ、入力バイトを一切変えないことを改めて確認した。2000ケースを公開順に連結したSHAは `3b842db6421d26ca34f04ad2f906d793302be8beed08e900a737352bd8cac5ae`。
- [公式ツール](https://img.atcoder.jp/ahc066/O25rQjiK.zip) のSHA-256は `a320640f3cf55504c29e1083e4c030cbcaf09fd681b42f10f2b21035a2011505`。採点CSVヘッダに別コンテスト名のURLが埋め込まれているが、採点・生成には上記のAHC066公式配布Rustを使用した。
- [ケース別得点](https://img.atcoder.jp/ahc_standings/ahc066/result.csv) の正の絶対点を使い、各ケースの基準値を最小にする。自分を加えた場合に基準が厳しくなったら、既存1,268人全員に同じ基準で再計算する。ケースごとに `floor((2*10^9*b+a)/(2*a))`、その和を得点とした。ここで `a` はその人の絶対点、`b` はそのケースの共通最小値。無効な絶対結果は0相対点として基準外。
- [公式結果JSON](https://atcoder.jp/contests/ahc066/results/json) の最終1位は `kurakura`。再構築したアーカイブの1位も `kurakura`、**1,893,330,847,366**。本番入力は候補凍結後にだけ処理した。公式データは順位と採点だけ使用し、参加者提出や解説は閲覧していない。

前回の監査の `official_audit.py` が原本のSHA、登録した凍結ソース、全ケースの再生、同じ基準の順位再集計を検査する。公式入力そのものや参加者全採点表は再配布しない。

## 再現コマンド

```sh
cp -r official/tools traced-tools
python3 instrument_w.py traced-tools/src/lib.rs
(cd traced-tools && cargo build --locked --release --bin gen)
curl -L https://img.atcoder.jp/ahc066/seeds.txt -o official-seeds.txt
curl -L https://img.atcoder.jp/ahc_standings/ahc066/input.csv -o official-input.csv
curl -L https://img.atcoder.jp/ahc_standings/ahc066/result.csv -o official-results.csv
curl -L https://atcoder.jp/contests/ahc066/results/json -o official-rank.json
python3 official_audit.py official-seeds.txt official-input.csv official-results.csv official-rank.json \
  official/tools/target/release/gen traced-tools/target/release/gen official/tools/target/release/vis \
  ./candidate ./baseline_single ./candidate.cpp exact \
  --freeze 819d11d0c561a56a299abbe963050a5c53feb0f7a70b1b617c88dfb980b9fc04 --cpus 0,1,2,3,4,5,6
python3 pack_case_results.py exact replay-results
```

CPU番号は利用可能なものを指定する。並列監査はCPUを各プロセスに固定し、絶対スコアと2秒以内の有効性を確認した。対照との性能差をCPU間の計時から判断していない。[公式監査集計](official_summary.json) と [ケース別明細](case-results/) を照合できる。ローカル再現であり、本番公式サーバーへの提出は行っていない。

## 第2周

上記は前回の公式監査。第2周の候補・同時間対照は1辞書840ms。旧510msのアーカイブを保持したうえで、元2,000ケースを公式生成器から改めて作り、新2腕の4,000出力を実際に採点する。全2,000のファイル番号、公式種、N/M/T、前回のケースSHA-256を個別に照合し、連結SHAも検査。各ケースの最小値を過去1,268人、過去510ms版、新しい同時間対照、凍結候補で作る。改善はケース別共通基準を全員に適用して比較する。別に候補だけ追加した場合も集計する。

[公式順位JSON](https://atcoder.jp/contests/ahc066/results/json) SHA-256: 941c97122d5a9cb6d06e016c97983bb77e24bd54160a771e3664556ca3a11ad1。元の絶対得点ファイルの公式ヘッダに別コンテストへのリンクがあるが、そのリンク先は使わない。公開ファイルのハッシュ、元の首位と相対点、ケースの対応を比較コードで再検証する。既存の第2周公式集計を [prior-authentic.json](results/prior-authentic.json) に固定している。

## 今回（第3周）の処理範囲

先に凍結した未使用ゲートが不通過のため、候補の本番出力は作成していない。本番値は上記の第2周の値で据え置き。`compare_official.py` は将来の通過候補について、真正 seed・ケース属性・絶対点・最終順位のハッシュ、全ケースの入力バイトと前回結果、丸めを照合する。もしケース別の最小値が変われば既存参加者にも同じ最小値を適用する。 
