# ライブラリ改修提案：比較証拠の包含フィルタ

| 問題 | 使った部品 | 不便 | 回避 | 改修案 |
|---|---|---|---|---|
| AHC025 | 比較履歴 Book::infer、bitset の包含 | 同じ袋ペアに対する数百の候補すべてで、物理的に候補へ含められない比較証拠まで繰り返し確認した。 | 袋対を固定したとき、証拠の非軽側がどちらの袋にも収まらないものだけ先に除く。等号は左右どちらかが収まれば残す。 | 順序を保持する固定容量の汎用フィルタを提案。元のスコア・比較を変えないことを独立テストで確認。 |

利用例：collect_containment_witnesses<Witness>(history, bagA, bagB, buf, includes, getSign, getLeft, getRight) が返す件数分を元の証明器に渡す。includes(big, small)。先に証拠をソートしたり、候補の一方が両袋にまたがる一般比較へ転用してはいけない。証拠集合の更新・袋の内容変更でフィルタを作り直す。

汎用案のテスト：

    g++ -std=gnu++23 test_containment_witness_filter.cpp -o /tmp/ahc-test-witness
    /tmp/ahc-test-witness

AHC025で用いた元の確認規則：既知の X≥Y に対し X⊆L かつ R⊆Y なら L≥R。完全同一時に元の strict bit を保ち、違えば全品正のため厳密になる。直近履歴限定で実施。exact hash、rank-DAG、推定、採用ロジックには使わない。元の一ファイル候補は candidate-speed.cpp。汎用ヘッダは導入提案を切り分けて保存し、既存ライブラリへの組み込みは別確認。
