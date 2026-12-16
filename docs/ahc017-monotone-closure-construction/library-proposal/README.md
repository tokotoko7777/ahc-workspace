# 固定候補の小さい異資源割当
AHC017で3辺を異なる日に置くと、各日の残りグラフが互いに変わらない。日別の正確な差分を小さい注入割当でまとめて比較できる。候補を手書きで3重ループする代わりの提案（採点採否は別）。4～8個を超える用途は最小費用流などを検討。普通の負費用も扱う。std::nullopt は不可能または不正な入力。
 
    const ahc::AllowedAssignment a[] = {{1,6},{2,2}}, b[]={{2,1},{3,7}};
    const std::span<const ahc::AllowedAssignment> options[]={a,b};
    const auto best=ahc::distinct_small_assignment<2>(options); // {1,2}, 7

生の問題の入力やスコアはライブラリへ入れず、resource, cost だけ渡す。今回本体では固定配列と同等のDFSを使った。汎用化で出力が変わらないかは採用前に固定仕事で再照合する。乱択小例で全直積と照合する手順：
 
    g++ -std=gnu++23 library-proposal/test_distinct_small_assignment.cpp -o /tmp/test-assignment
    /tmp/test-assignment

## 同じ日を使うと費用が単純加算できない場合
tiny_partition_plan.hpp の各行は異なる日、列はその日にまとめて入れる項目のビットマスク。末尾に付け足す元の単辺費用ではなく、部分集合をまとめて入れた後の正確な増分を用意する。別日どうしだけが独立。異日割当に失敗した過去の想定を緩める。

    using Row = std::array<std::optional<std::int64_t>, 4>;
    const Row costs[] = {{0, 8, 8, 7}, {0, 7, 7, 30}};
    const auto a = ahc::tiny_partition_plan<2>(costs);
    // 両項目を日0に置く合計7。別日強制では15、項目別合計とも異なる。

3辺（8状態）と局所的な候補日だけを使い、後半の既割当を少数巻き戻す案が次。本体に未導入。38,000個を全列挙で照合（合法35,403、そのうち同資源を共有する最適解31,961）。この頻度は合成例の性質であり実盤収率を意味しない。
