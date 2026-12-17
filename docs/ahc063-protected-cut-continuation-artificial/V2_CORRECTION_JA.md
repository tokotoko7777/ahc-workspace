# 訂正は状態assert 1行（コホート不変）

4687211a41569adfe7b6e169f0024532f469c78ae6fb567ec8ab2144c2dd5a8c の人工固定版は安全語の再生照合を通った後、尾の重複位置を頭に限定したassertで止まった。公式[AHC063問題文](https://atcoder.jp/contests/ahc063/tasks/ahc063_a?lang=en)の Problem Statement の座標条件と Move→Eating→Biting の規約を読み直した。尾は任意の非尾要素1つと同じ位置でもよく、他はすべて異なる。[自分たちの旧再生器](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/docs/ahc063-inventory-locked-suffix/candidate.cpp#L77-L95) Git blob dff926d88e68f70725f44806ee2d49a4e97a4fb1 も、給餌では旧尾を残し、無給餌では旧尾を落としてから末尾を除く内部の衝突を探す。

初期状態の全座標は異なる。給餌時の新頭は餌のセルなので旧身に無く、既存重複は尾を含んだまま、相手の添字だけ1つ進む。無給餌時は旧尾を先に落とすので新頭と同じ候補は高々1。この場所が新尾なら切る必要はなく、途中なら切った後の尾は頭と重なる。よって検査は「尾以外の相互重複ゼロ」とすれば必要十分（この不変条件だけについて）。首と尾の重複を許しても首へのUターンは依然不可。完全キーは尾を省略しない。公式採点器や旧ソルバ実行は行わない。

```diff
- assert body_unique == len(s.body) or (body_unique == len(s.body)-1 and s.body[0] == s.body[-1])
+ assert len(set(s.body[:-1])) == len(s.body)-1
```

母集団・探索深さ・全3腕・比較・採否は不変。別QAは2履歴×(頭と尾、首と尾、2番目の胴体と尾）の到達可能な重複、非尾同士の1不正局面のみ。別QAの件数は本試験の分母に足さない。V1の前段の未起動SHA照合と初回RC1も別保存。
