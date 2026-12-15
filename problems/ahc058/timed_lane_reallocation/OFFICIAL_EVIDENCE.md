# AHC058: 本番比較の前提

- [公式問題・採点方法](https://atcoder.jp/contests/ahc058/tasks/ahc058_a) は、2秒／1,024 MiB、500ターン。本番150件について **それぞれ** `round(100000 × log₂(最終りんご数))` を求めて合計し、最大化する。同点は同順位。終了後システムテストなし。相対スコア、ケース別分母はない。りんご数合計の対数ではない。
- [公式結果JSON](https://atcoder.jp/contests/ahc058/results/json) を取得し、本番1位は **fishylene** と確認。JSONの順位オブジェクトにスコアフィールドはない。[公式順位表](https://atcoder.jp/contests/ahc058/standings) は公開取得ではログインに移った。スコア付きJSONと `https://img.atcoder.jp/ahc_standings/ahc058/{input,result}.csv` の再取得も、この作業では成功しなかった。旧研究でも後者は403、数値首位は確認できていない。
- 公式問題・[公開質問欄](https://atcoder.jp/contests/ahc058/clarifications?lang=en)に本番150件の対応を示すファイルを発見せず。本ページの推定パス `seeds.txt` は404。公式配布[ローカルツール](https://img.atcoder.jp/ahc058/UpvAVdx6.zip) ZIP SHA-256 `580fa32d99059c78dbe87310b6de771cb64c385c4bf461c7f2865336c9a99ac8`。含まれる `seeds.txt` SHA-256 `6d506216aa5bad159f167e2535293b4e5ec8e1073b64449d30b66b460ebf6da0` は100行の整数0–99で、本番150件との同一性を確認できない。今回の配布群はそれらの回帰試験であって本番の一部を特定したものではない。
- 結論は **本番順位未判定**。首位とローカル150件を仮に比較したり、サンプルを倍率で換算して本番得点を推定したりしない。将来、同一150件および首位公式得点の両方を取得できた場合に限り、調整を凍結した単一C++23からケース別公式丸めを再確認する。公開参加者のコード・解説は見ていない。
