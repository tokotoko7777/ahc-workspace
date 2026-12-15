# 公式本番比較の証跡

- [公式問題](https://atcoder.jp/contests/ahc067/tasks/ahc067_a)／[公式質問回答](https://atcoder.jp/contests/ahc067/clarifications)。2秒、1024MiB。最短手数を `T` として到達可能なら `round(10^6 log2(T/N))`、到達不能なら1点。得点を最大化する。本番は150ケース、終了後の別システム採点はない。全150件の整数得点の和で等しい得点は同順位。
- [公式順位結果JSON](https://atcoder.jp/contests/ahc067/results/json) はHTTP 200。1,503件の順位の1位は `udon1206`。数値得点欄はない。[公式順位表](https://atcoder.jp/contests/ahc067/standings) のJSONは未認証からログインページに遷移。
- [本番seedの候補](https://img.atcoder.jp/ahc067/seeds.txt)／[ケース対応表](https://img.atcoder.jp/ahc_standings/ahc067/input.csv)／[ケース別結果](https://img.atcoder.jp/ahc_standings/ahc067/result.csv) はすべてHTTP 403。公開状態で元150ケースを特定できなかったため、正式な首位超えは **未判定**。
- [公式ジェネレータ・ビジュアライザ](https://img.atcoder.jp/ahc067/BpPfrS30.zip) はHTTP 200、SHA-256 `4236f283383b3384ef1fa92a60e0326f030bad1de06ef9002d0888886b187baa`。公式配布のseed 0–99 は100ケースで、本番群ではない。別seedで150件を生成しても混ぜない。配布・別seedのどちらも同じ丸め式で公式Rustと独立BFSを照合した。AtCoderへの提出、他者の提出閲覧は行わなかった。
