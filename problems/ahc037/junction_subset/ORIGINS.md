# 出典・検証条件

- [AtCoder公式問題](https://atcoder.jp/contests/ahc037/tasks/ahc037_a)、
  [質問回答](https://atcoder.jp/contests/ahc037/clarifications)（追加回答なし）、
  [公式Rustジェネレータとvis](https://img.atcoder.jp/ahc037/WneGTzJP.zip)。
  公式zip SHA-256 `2cabb0d33a2af69d250b753038ba065fd67de02b32911ac3769e6f8fa74774bf`。
  N=1,000、各座標列は重複なし・各1点は0、残りは[1,10^9)一様の重複なし抽出をシャッフル。
- 最大5,000操作、2秒／1,024MiB。絶対得点は `round(10^6 N L / (1+C))` で大きい方がよい。
  Lは最大座標、Cは単調辺の費用の和。本番は150ケースの合計で、システムテストはない。
- [公式結果JSON](https://atcoder.jp/contests/ahc037/results/json)の1位は **Rafbill**。
  JSONに得点なし、[公式ケース得点](https://img.atcoder.jp/ahc_standings/ahc037/result.csv)と
  [ケース対応](https://img.atcoder.jp/ahc_standings/ahc037/input.csv)はHTTP403、
  [順位のみのALE-Benchアーカイブ候補](https://huggingface.co/datasets/SakanaAI/ALE-Bench/blob/main/ahc037.zip)は
  配布エンドポイントHTTP404。**本番首位の点数と本番同一ケースでの比較は未確認**。
  公式配布100ケースと本番150ケースを混同しない。
- 2026-12-15作業開始時の[main](https://github.com/tokotoko7777/ahc-workspace/tree/9fb81532ac1f2092309b1e2887756e6c590c9c4d/problems/ahc037)
  は空ディレクトリ、AHC037を対象とする既存PRなし。関連枝は
  [中継点の合成](https://github.com/tokotoko7777/ahc-workspace/tree/11e02827a706e05022f50a3f7956541fa388f9ea)、
  [同じ中継点集合の親変更](https://github.com/tokotoko7777/ahc-workspace/tree/38ce41a25380bb0b6d5b409da8631270b8a3f62f)。
  同集合の比較は未使用28件で3方式すべて同点。`incumbent.cpp` は後者を同じ枝のバンドラで
  単一化。`junction_subset.cpp` はそのMITソースを出発点とし、`heap` 腕で元の結合関数を呼ぶ。
- 公式利用は採点、入力生成と公開順位だけ。他の参加者の提出・解説は見ていない。
