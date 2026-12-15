# 長方形の割当てと、列の使用停止

既存の library/hungarian.hpp は正方形で1回解くAPI。AHC048では候補在庫の方が引渡しより多く、時刻のせいで使えない組があります。ある在庫を外すごとに、残った対応と双対を使い、消えた枠だけ探し直したかったのが動機です。

    using R = RectangularAssignment<long long>;
    R m(2, 3, {4, 1, 5, 2, 0, R::forbidden});
    auto a = m.solve();                       // 合計3
    int remove_column = 1;
    auto b = m.without(*a, std::span(&remove_column, 1)); // 合計7
    // aは変更されません。割当てきれない場合はstd::nullopt。
    auto jobs = m.assignment(*b);            // {2, 0}

候補版。盤面の色、材料の残量、締切などはソルバ側に置く。課題の提出用コードは既に凍結済みなので、このヘッダへの切り替えはしていない。公開ライブラリに追加する際は、既存の正方形APIを壊さず、狭い行列と不可能ケースの速さを確認する。利用例・乱数試験はこのフォルダのテストに含む。
