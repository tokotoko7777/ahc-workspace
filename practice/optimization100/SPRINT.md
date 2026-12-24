# 短期AHC 実戦編　101〜110

[全120問の索引](README.md) · [独自の10問](LAB.md) · [集配から始める](101/README.md) · [複数ロボットの配車](110/README.md)

終了済みの4時間コンテストの公式問題文を参考にした、自作のスコア型10問です。制約と採点を変えてあります。どの解答も最適性の保証はありません。

問題を開き、先頭に並ぶ部品を1回ずつ `main.cpp` に貼ります。次に `solve.cpp` のうち `#include "library/…"` の行だけ除いて貼ります。標準ヘッダは残してください。

| 問題 | 実装で使う工夫 | 解答 | 参考にした公式問題 |
|---|---|---|---|
| [101 遅配と積載上限のある宅配便](101/README.md) | 時間窓と積載を守るペア挿入 | [solve.cpp](101/solve.cpp) | [AHC006](https://atcoder.jp/contests/ahc006/tasks/ahc006_a) |
| [102 通信が途切れる鍵付き迷路](102/README.md) | 鍵の有無を含む前向き・後ろ向き DP | [solve.cpp](102/solve.cpp) | [AHC009](https://atcoder.jp/contests/ahc009/tasks/ahc009_a) |
| [103 隣接関係を残す学区再編](103/README.md) | 境界辺の本数と連結性を別々に管理 | [solve.cpp](103/solve.cpp) | [AHC024](https://atcoder.jp/contests/ahc024/tasks/ahc024_a) |
| [104 二段取りできる倉庫クレーン](104/README.md) | 退避をまとめて1手にするビーム | [solve.cpp](104/solve.cpp) | [AHC026](https://atcoder.jp/contests/ahc026/tasks/ahc026_a) |
| [105 重複キーのある速記盤](105/README.md) | 順番は焼きなまし、場所は DP で復元 | [solve.cpp](105/solve.cpp) | [AHC028](https://atcoder.jp/contests/ahc028/tasks/ahc028_a) |
| [106 回転スタンプで色を合わせる](106/README.md) | 古い影響を消してから新しい差分を足す | [solve.cpp](106/solve.cpp) | [AHC032](https://atcoder.jp/contests/ahc032/tasks/ahc032_a) |
| [107 残土輸送の配車と空車回送](107/README.md) | 最小費用流の輸送量を有向経路に変換 | [solve.cpp](107/solve.cpp) | [AHC034](https://atcoder.jp/contests/ahc034/tasks/ahc034_a) |
| [108 壊れ物を守るスライド仕分け](108/README.md) | 幅外の完成解も保存するビーム | [solve.cpp](108/solve.cpp) | [AHC042](https://atcoder.jp/contests/ahc042/tasks/ahc042_a) |
| [109 当番表を生む引き継ぎ規則](109/README.md) | 近傍ごとの成果を測って選択率を調整 | [solve.cpp](109/solve.cpp) | [AHC044](https://atcoder.jp/contests/ahc044/tasks/ahc044_a) |
| [110 交差する搬送ロボットの配車](110/README.md) | 仮割当と予約付き時空間 BFS を分離 | [solve.cpp](110/solve.cpp) | [AHC046](https://atcoder.jp/contests/ahc046/tasks/ahc046_a) |

## どこを借りるか

- **経路の順序と別の決定を同時に扱う**　[101](101/solve.cpp) は注文選択、[105](105/solve.cpp) はキーの選択、[107](107/solve.cpp) は輸送量、[110](110/solve.cpp) は割当と衝突回避に使えます。
- **取り消しが壊れやすい**　[103](103/solve.cpp) は境界数と連結性、[106](106/solve.cpp) は重なりを含む差分の適用と巻き戻しを扱います。
- **途中の順位と完成時の得点が違う**　[104](104/solve.cpp) は1層を1箱の完了にそろえ、[108](108/solve.cpp) は幅から漏れた途中解も保存します。
- **1手がその後の全行動に効く**　[102](102/solve.cpp) は前後の表を結合し、[109](109/solve.cpp) は全シミュレーションと近傍ごとの成績を使います。

## 検証

問題番号のディレクトリが並ぶ場所で実行します。自分の実行ファイルを使うときだけ最後の行を使います。

```sh
python3 judge.py 110
python3 judge.py 110 --input 0
python3 judge.py 110 --exe ./my_solver
```

各問12件の固定入力で、出力を別の Python コードで採点し、制約と得点の一致を確認しました。116 件で基準より改善、4 件は同点でした。基準は各問の入出力例に記載しており、何もしない解を使う場合もあります。探索量をそろえた手法比較ではありません。

| 問題 | 基準解 | 改善 / 12 |
|---|---|---:|
| 101 | 先頭 K 件を集荷直後に配送 | 12 |
| 102 | 失敗なしの最短路を送った後、残りは上 | 12 |
| 103 | 初期地図をそのまま出力 | 12 |
| 104 | 全てを右隣の山に退避。右端の次は左端 | 12 |
| 105 | 入力順で重ねずに打ち、各文字は番号最小のキーを使う | 12 |
| 106 | 何も押さない盤面 | 11 |
| 107 | 余剰・不足をそれぞれ入力順に突き合わせ、容量ずつ輸送 | 12 |
| 108 | 操作せず0点 | 11 |
| 109 | 全員が奇数・偶数とも先頭の候補へ引き継ぐ | 11 |
| 110 | 全台が開始地点に留まる | 11 |
