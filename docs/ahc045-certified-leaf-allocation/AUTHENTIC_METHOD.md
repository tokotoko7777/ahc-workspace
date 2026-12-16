# 今回の本番照合手順
1. 候補・ゲート・独立92×5の事前結果を別々のパックに保存し、Libraryから読み戻して一致してから実施。生成器に公式公開seedを渡した3,000件全てで旧監査の入力SHA、公開のケース表のメタデータ、元の順序が一致。真座標は公式テスタとソルバ終了後の独立検査だけに渡す。
2. 当時の絶対点表の全体のSHA-256を以前の監査と照合。1,299人の3,000列から失敗値を除く各列の最小値を取り出し、公式の倍率でケースごとに四捨五入して加算。旧正式版の絶対点は同じ入力SHAと公式／独立一致済みの前回記録を使用。凍結版の実出力は今回の公式対話と独立採点で再測定。
3. 最小値を更新した場合、新旧の候補だけでなく全1,299人にも同じ最小値を適用。相対点は整数式と十進等倍丸めで3,000件を別計算。候補間をいっしょに追加して歴史の順位を水増ししない。順位は当時の数値参加者に1人だけ追加した場合の相当順位。外部への提出はない。
4. [公開の独立な順位JSON](https://atcoder.jp/contests/ahc045/results/json) でも上位3人の順が nikaj / eijirou / ymatsux と一致することを確認。公開表の全3,415行は順位・参加関連の行を含み、採点3,000列に数値を持つ1,299行とは区別する。公開の本文・数値のみで他参加者の提出やコードは読まない。

[公式絶対点CSV](https://img.atcoder.jp/ahc_standings/ahc045/result.csv)、[公式入力CSV](https://img.atcoder.jp/ahc_standings/ahc045/input.csv)、[公式問題の生成seed](https://img.atcoder.jp/ahc045/seeds.txt)、[前回201位の記録](https://github.com/tokotoko7777/ahc-workspace/blob/8e9bc40db101e1d5e65415618a1518ecf0feb063/docs/ahc045-boundary-swap/OFFICIAL_EVIDENCE.md)。
