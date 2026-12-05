# 方向付きグリッドの確率遷移を gather で更新する案

解の評価に使う前向き DP で、壁に阻まれたときは留まり、通れるときは確率 `p` で留まり `q=1-p` で指定方向に進む。移動先への加算をセルごとに散らして書くと、分岐と不連続な書き込みが必要になる。一方向に固定すると各移動先に来る隣接セルは最大1つなので、次の分布を移動先から直接計算できる。

```cpp
next[i] = stay_weight[i] * previous[i]
        + enter_weight[i] * previous[i + offset];
```

上・下・左・右の `offset` は `+W, -W, +1, -1`。壁や行境界をまたぐ流入の重みは0。配列の範囲外を読む領域は別ループ。壁で完全に停止するセルの `stay_weight` は1。吸収点は評価に応じて到着分を回収してから0にする。入力行と出力行を分け、全バッファの非重複を保証できる実装だけでカーネル内部に `__restrict__` を付ける。同じ配列に上書きするAPIにはしない。

## AHC009の実測

- [候補の差分](https://github.com/tokotoko7777/ahc-workspace/blob/1c8b5e8416a5804141b3c7cf1465f76fb9ba9a59/problems/ahc009/experiments/grid-forward-restrict.patch) は `GridCoordinate::forward` のみを変更。 [愚直な scatter との検証差分](https://github.com/tokotoko7777/ahc-workspace/blob/abd20764b5b43c3520b4f18a04ea910c94fe4d8d/problems/ahc009/experiments/grid-forward-restrict-check.patch) を続けて適用して GNU C++23 でビルドし、公式配布100件で各1600行を比較。160,000行すべて一致。
- [固定仕事量での比較](https://github.com/tokotoko7777/ahc-workspace/blob/177d98a9dc01acb7e4c1546c36314dc38f771faf/problems/ahc009/benchmarks/grid-forward-restrict-fixed-profile.jsonl) は新旧16件すべて出力ハッシュ一致、14/16件で短縮、合計実行時間3.90%短縮。GNU C++23 の最適化レポートで当該ループの128-bitベクトル化を確認。非重複指定なしの gather は逆に3.47%遅かった。
- 固定仕事量の時間差は、同じ時間での得点差を保証しない。提出版への採否は別途同じ時間予算で採点する。

## 汎用部品にする場合

定方向・固定矩形・1ステップの遷移に対象を絞る。任意グラフや複数流入には適用しない。等価な scatter をテスト用に残し、幅1、端の壁、袋小路、吸収点、ランダムな開口マスクと分布を比較する。処理系と盤面サイズを変えて計測し、効果がなければ単純な scatter を残す。これは改修提案で、既存ライブラリのAPI変更ではない。

## 2026-12-05: 前向きスコア計算への適用

同じ gather を、序盤から終盤まで使う `Maze::score_only` に適用。[試作差分](../../problems/ahc009/experiments/grid-score-gather.patch)。保存済み操作列25件から部分変更した9,600候補で、scatter と gather の得点がビット単位で一致。同じ候補を2反復ずつ測った[カーネル単体](../../problems/ahc009/benchmarks/grid-score-gather-kernel.jsonl)の合計は8,413ms→536ms。ループ順は交互。これは採用版全体の倍率ではない。[全体の固定仕事量](../../problems/ahc009/benchmarks/grid-score-gather-fixed-profile.jsonl)で同じ出力の16件は約6%短縮したが、同じ1.80秒での[未使用40件](../../problems/ahc009/benchmarks/grid-score-gather-confirm.tsv)は−960,131点だったため、全段階への適用は見送り。探索の予算配分を変える場合は、全体得点と時間も別に確認する。

## 2026-12-06: 序盤の逆向き期待値にも固定シフトを使う

[試作](../../problems/ahc009/experiments/grid-backward-gather.patch)は `GridCoordinate::backward` だけの変更。移動先を読むので向きは前向き gather と逆。壁では出られないセルの重みを1、隣から読む重みを0にする。ゴール到達の報酬は毎手変わるが、その方向からゴールへ入る外部セルは最大1個なので、ループ終了後にその値だけ上書きする。分岐をループから除きながら、元の演算順も維持できる。4件の検証版で全ての更新行を旧版と照合。[固定仕事量16件](../../problems/ahc009/benchmarks/grid-backward-gather-fixed-profile.jsonl)の出力ハッシュは全件一致、16件すべて短縮、合計時間8.22%短縮。[同時間の開発24件](../../problems/ahc009/benchmarks/grid-backward-gather-dev.tsv)は+421,413点。採用判断は別の未使用ケースと公式配布100件で確認する。
