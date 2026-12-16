# 再利用できる小部品
- [2セル解除での到達判定](library/two_gate_atlas.hpp) と [使用例](examples/two-gate-window.cpp)。空き連結成分へ縮約してから二セルだけ開く時に使う。前提は最大次数4、閉セルIDは各時相で一意。実際の二段階判定は trace_index.cpp。索引を使う価値は現実の候補数と実行時間で判断。
- [同時締切の部分集合DP](library/harvest_subset.hpp) と [追加の期限付きDP](library/harvest_stagger.hpp)、[使用例](examples/harvest-window.cpp)。8スロット以下で「同じ段階に入れた節点は互いを助けられる」場合。前段階+今段階の集合で依存を判定。固定候補集合に対して厳密。実問題の出力は sync_batch.part / stagger_batch.part。

提案ファイルを使用するかは、ライブラリを管理する側で実問題とテストを合わせて確認する。成果パックの外へのGit書込みはしていない。
- [局所境界の厳密な連結照合](library/phase_boundary.hpp)、[使用例](examples/boundary-window.cpp)。同じ時相、変更セル8以下、固定閉塞を開けないという条件で隣接と外部需要を縮約。複数セル同時変更に使えるが、区域外の別作物が変わるなら索引は作り直す。実装は graph_batch.part、合成テストは test_phase_boundary.cpp（独立BFS 450,700件）。
