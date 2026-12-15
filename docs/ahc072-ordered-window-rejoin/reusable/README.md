# 世代付き64bit訪問集合（ライブラリ提案）
ビームの各深さなど、訪問表の中身を短い周期で全消去する用途。空きスロットの世代番号を更新するため、通常のclearはO(1)。ハッシュ済みの64bitキーを受け付け、挿入順や反復は提供しない。正確な盤面の等価判定が必要な用途では、ハッシュ一致後に元の状態も照合する。AHC072では合流点の採用条件は盤面自体の完全一致。

    ahc::StampedU64Set seen(2048);
    for (const auto& layer : layers) {
        seen.clear();
        for (const auto& child : layer)
            if (seen.insert(child.hash)) keep(child);
    }

    g++ -std=gnu++23 test_stamped_u64_set.cpp -o test-stamped && ./test-stamped

AHC072候補のStampSetはこの設計を単一ファイル内へ展開した最小版。候補コードと固定テープの検証は ../METHOD.md を参照。今回は汎用改修提案として保存し、共通ライブラリへの適用は別PRで判断できるようにした。

## 底が低いビットの8要素スタック

1〜15を最大8個、32bitに詰める。空は0、末尾が上。上の連続部分を反転して相手に積む場合を、構造体コピーなしで計算する。AHC072の帰巣・高さ制限・壁の判断は汎用コンテナに混ぜない。

    auto [lower, piled] = ahc::nibble_stack::move_reversed(0x1234, 0x56, 1);
    // lower = 0x4, piled = 0x32156

    g++ -std=gnu++23 test_packed_nibble_stack.cpp -o test-packed && ./test-packed
