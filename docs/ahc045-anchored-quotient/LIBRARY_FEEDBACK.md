| 問題番号 | 使った部品・やりたいこと | どこで困った・回避したか | 提案・状態 |
|---|---|---|---|
| AHC045 | 部分木の切断、正準MSTの返答で定員を維持して二群の所属を変える | 以前の全群切断APIでは、問い合わせに含まない大群の芯や、その根の所属固定を表せない。旧木の根だけ接続し、局所部分の定員と根条件でマスクを絞った | [anchored_tree_recut.hpp](library/anchored_tree_recut.hpp) は距離モデルと独立。 [使用例](examples/anchored_recut.cpp)、[4万個の独立照合](tests/test_anchored.cpp)、[実際の使用](src/anchored.inc)。研究のみ。generic例の retain_edges は残す接続を指定するだけで、元のMSTにない辺を強制する機能はない。 |
| AHC045 | 質問候補を局所得点順に並べる | 一時 `tuple` に `vector<int>` の実体を入れると、比較1回ごとに確保とコピー。スカラーキーで先に比較し、必要な場合だけ既存配列を参照比較 | [固定仕事テスト](tests/test_sort.cpp)。全順位同一。全ソルバに対する倍率と区別。 |
