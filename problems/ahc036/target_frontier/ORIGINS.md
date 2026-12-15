# 出典と版

- [AtCoder公式問題](https://atcoder.jp/contests/ahc036/tasks/ahc036_a)、
  [質問回答](https://atcoder.jp/contests/ahc036/clarifications)、
  [公式Rustジェネレータとvis](https://img.atcoder.jp/ahc036/e5f02df53f30d36e.zip)。
  ツールzip SHA-256 `6eb27811e0af9703ec36fc8bd44efdec110d1faa762161d4934d0a29d232944b`。
  公式visのスコアは標準エラー出力。
- [公式の本番seed](https://img.atcoder.jp/ahc036/seeds.txt)
  SHA-256 `607aca150bd5f8f062937b02e6d14c15f7661aefbd279f150043e6d7e47f8d3c`、
  [ケース対応](https://img.atcoder.jp/ahc_standings/ahc036/input.csv)
  SHA-256 `f8cfcd01fcd78ecd9d6573189e369985306768c61577e7d4a3c79e5a9225b19f`、
  [公式得点CSV](https://img.atcoder.jp/ahc_standings/ahc036/result.csv)
  SHA-256 `da6d10f8d1339445009649d4e746709ca24751329a3434eb3ed645043174dccb`。
  本番2,000件、ケース毎に `round(10^9 × 公式最小更新数 / 更新数)`、不正解は0。
  最終1位は **soumat、1,872,786,019,642**。
  ソースは[公式結果](https://atcoder.jp/contests/ahc036/results/json)と公式得点表。
- [main](https://github.com/tokotoko7777/ahc-workspace/tree/9fb81532ac1f2092309b1e2887756e6c590c9c4d/problems/ahc036)
  にAHC036の解答はなし。関連PR検索は一致なし。
  以前の[まとめて更新](https://github.com/tokotoko7777/ahc-workspace/tree/fb26d23b729e0e30e19da4d6181bd0421588196e)、
  [窓の経路](https://github.com/tokotoko7777/ahc-workspace/tree/5f1878dec204f611343c7e8b7a9066b7a0d8e3c3)、
  [同条件の本番監査](https://github.com/tokotoko7777/ahc-workspace/tree/2deddb2a4c35d9bfdbddaa21523042a8f17842c2)
  を照合。今回の`incumbent.cpp`は本番監査枝の`main.cpp`を同じ枝のバンドラで単一化したもの。
  監査で使った凍結窓経路と監査枝は問題実装に差分なし。
- 過去の凍結版では本番2,000件の信号更新合計3,095,915、同じケース別基準で1,048,370,275,931。
  新版の未使用ケースはこの2,000件と別。新版の本番順位や1位超えは判定しない。
- 配布サンプル解のソースや、他の参加者の提出・解説は参照していない。
