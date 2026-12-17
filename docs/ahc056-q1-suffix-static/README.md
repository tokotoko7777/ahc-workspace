# AHC056：Q=1の厳密端点を軽いC++にする

[理論と人工の証拠](../ahc056-full-trace-recoding-design/README.md) のQ=1だけを実装。**静的なコード作成のみ。このstageのコンパイル、人工再現、自然入口、公式・採点・計時・Gitは未実行。** AHC048正式測定のCPUには重ねない。AHC056の40位相当版は変更していない。

- [q1_suffix.hpp](q1_suffix.hpp)：各セル別の固定出発語 → 最小C(Q=1)、必要時だけ初期盤と規則。真の同語を群に畳む前のsuffix orderとLCPを含め、O(V+X log(X+1))・線形メモリ。ハッシュ一致や比較文字数の推定に頼らない。
- [q1_endpoint.cpp](q1_endpoint.cpp)：合法最短の固定stdin/旧stdoutを読んで、Q=1の最小C+1と旧C+QのみをJSONで返すoffline入口。選定モードのみ厳密に改善し全手・全目標時刻が一致する候補を採る。旧原本は別ファイルへバイトそのまま返せる。現行 solver に挿したものでも順位更新でもない。
- [DESIGN.md](DESIGN.md)：終端値、bounded LCPの持越し、同語・真prefix、出力復元と計算量、停止安全性。
- [VERIFY_LATER.md](VERIFY_LATER.md)：人工の独立テストだけ先に行い、既知24を使う場合の研究計測を別扱いにする事前案。実施は別のGo後。
- [q1_suffix_test.cpp](q1_suffix_test.cpp)、[verify_when_approved.sh](verify_when_approved.sh)、[bundle_offline.py](bundle_offline.py)：小盤・境界・中断の検査と単体GNU C++23の再現を用意したのみ。テスト結果はまだない。

[問題文](https://atcoder.jp/contests/ahc056/tasks/ahc056_a)の命令・壁・得点規則、既存の自作コードだけ。旧の出力を梯子にして他者の提出・解説は見ない。
