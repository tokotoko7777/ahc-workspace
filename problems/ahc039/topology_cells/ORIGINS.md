# 出典

- [AtCoder公式問題](https://atcoder.jp/contests/ahc039/tasks/ahc039_a)、
  [公式質問回答](https://atcoder.jp/contests/ahc039/clarifications)（追加回答なし）、
  [公式生成器・vis](https://img.atcoder.jp/ahc039/KNtTkgAy.zip)。
  公式zip SHA-256 `e9f3a1f20e899e7781eaefcafeb71718a96e96f52822e3204a42be258d037f43`。
  サバ・イワシ各5,000点はそれぞれ10〜25クラスタから生成。座標0〜100,000。
- 本番は150件の絶対点の合計。点数は`max(0, サバ−イワシ+1)`。本番後の追加判定なし。
  [公式結果](https://atcoder.jp/contests/ahc039/results/json)の1位は **terry_u16**、
  [AtCoderの順位・得点入りALE-Benchアーカイブ](https://huggingface.co/datasets/SakanaAI/ALE-Bench/blob/main/ahc039.zip)の
  `standings_scores.csv` 先頭は **566,997**。zip SHA-256
  `34d478f166334d6c8a0f7e0d03f6b5c17c557eeff9f163d5510ecc8605a9f3cd`。
  公開配布100件を本番150件と扱わない。本番再現のケース証拠がなく、新版の順位は未判定。
- [main](https://github.com/tokotoko7777/ahc-workspace/tree/9fb81532ac1f2092309b1e2887756e6c590c9c4d/problems/ahc039)
  は空。既存のAHC039関連PR検索は該当なし。
  [共通行アンカー](https://github.com/tokotoko7777/ahc-workspace/tree/39ff40a8cce317a2ed00157ebb8cefefeeff0b16)と
  [隣列重複](https://github.com/tokotoko7777/ahc-workspace/tree/afa01fc73184f6fe316465a5c67f924057b6f4b9)
  を照合。参照基準`incumbent.cpp`は後者をその枝のバンドラで単一化。
  旧の広い形状の追加比較では、同時間に近い旧形状の平均3,323.75→3,429.67（別seed24件）。
- 他参加者の提出コード・解説記事・動画は参照していない。
