# 固定された候補集合のマスク別上位2値

各候補の基礎得点は正、枝によって有効集合と倍率だけ変わる場面向け。例えば「証明が残り2/1/0」の集合に 0.14 / 0.55 / 1.0 を掛け、小集合の最大値と次点が必要なとき。計算は固定基礎得点を1回ソートし、層ごとの上位2ビットだけを見る。倍率が負なら順序が反転するので対象外。得点が変わったら新しい表を作る。64候補まで。
 
    ahc::MaskedTopTwo lookup(scores);
    std::array<ahc::MaskedTopTwo::Tier, 2> t{{
        { lookup.project(unproved), 0.2 },
        { lookup.project(proved),   1.0 },
    }};
    auto [best, second] = lookup.best_two(t);
 
※ これは汎用部品の分離提案であり、凍結済み提出ファイルを後から書き換えたものではない。凍結版で同型の計算を使っている場所は `shared_layers.inc:bestAskFast`。
 
テスト: `g++ -std=gnu++23 test_masked_top_two.cpp -o test && ./test`。最大64件、空集合、同値、0倍率、重なったマスクを含め6万件を愚直ソートと照合。
