# AHC009: 初期解への短い先行探索と固定シフト評価

どちらも方向レーン版を対照とする。同じ1.80秒設定、GNU C++23、直列比較。

- 有望な別経路2本に2手・3手の探索を先に掛ける案は開発24件で +460,458、上位2改善除外 −393,795。代わりに現時点の最良経路に同じ探索を掛ける対照実験は開発 +2,193,055、上位2除外 +446,220。後者の未使用40件は +389,648 だが上位2除外 −1,598,805。どちらも不採用。
- 方向別の利得計算で、隣接セルへのアクセスを固定シフトにし、壁で塞がった方向だけビットマスクで無効化。固定仕事量16件は全出力が一致し、どの件も短縮、全体で4.93%短縮。開発24件 +143,016、未使用40件 +1,711,352 と別の64件 +1,008,413。計104件 +2,719,765、上位2改善除外 +491,603。
- 固定シフトの公式配布100件は7,530,225,331点。対照 +283,302（31改善・11悪化・58同点）だが上位2改善除外 −419,031。従来最高7,530,341,127より低かったので採用保留。全件合法、最長1.814192秒。公式・独立浮動小数点・整数厳密の再採点がすべて一致。

[先行探索開発](early-shortlist-dev.tsv)・[先行探索未使用](early-shortlist-incumbent-confirm.tsv)・[固定シフト固定仕事量](grid-coordinate-masks-fixed-profile.jsonl)・[固定シフト公式配布比較](grid-coordinate-masks-official.tsv)・[固定出力](official-grid-coordinate-masks-7530225331-actions.tsv)。

### 2026-12-06: 固定シフト・壁マスク採用（公式配布100件）

- **7,531,844,082点**（従来最高 +1,502,955）。同じ1.80秒の旧版 7,529,668,718 に対し +2,175,364、35改善・11悪化・54同点。最大2改善を外しても +1,143,170。全100件合法、最長1.821244秒。初回は7,530,225,331、未使用2組・計104件は +2,719,765（最大2改善除外 +491,603）。
- [採用ソース](https://github.com/tokotoko7777/ahc-workspace/blob/837028beae4ca28bbfb2743b38420ae791fb8608/problems/ahc009/main.cpp)・[固定出力100件](https://github.com/tokotoko7777/ahc-workspace/blob/b649540652bb73c6a42ce53e03c2fc1b9355cb59/problems/ahc009/benchmarks/official-grid-coordinate-masks-7531844082-actions.tsv)・[対照と比較](https://github.com/tokotoko7777/ahc-workspace/blob/bd5d458db21735e810d0acc8a1e6e38a782bf96c/problems/ahc009/benchmarks/official-grid-coordinate-masks-repeat-paired.tsv)。公式・独立浮動小数点・整数厳密の再採点で一致。SHA-256: ソース `63fc57da9aec5a47a3e32d3eb6b81b786f9362b168b7231c646726d0dde8f538`、出力 `b0885e14720d8d099a34cc07d55882fa600acc816af5b8ceba895548c4c43ca1`。
- ビルド: `g++ -std=gnu++23 problems/ahc009/main.cpp -o /tmp/ahc009-best`。再採点: `python3 problems/ahc009/replay_action_archive.py problems/ahc009/benchmarks/official-grid-coordinate-masks-7531844082-actions.tsv "$AHC009_INPUT_DIR" "$AHC009_VIS"`。
- 目標値との差は15,990,099点。配布100件であり本番順位の比較は未判定。次は終盤で、盤面上の未到達確率の偏りに応じて停滞した区間の再構築を検証する。
