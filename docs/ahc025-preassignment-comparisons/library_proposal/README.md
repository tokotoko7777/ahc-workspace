# 2区画の配属を数値の重さなしで厳密比較
固定部分 H,L と未配属 U（重複なし）、同じ U をHへ振る二つの候補 S,T を与える。two_bin_squared_contrasts(H,L,U,S,T) が返す2行の天秤符号を掛ければ二乗和の候補差の符号がわかる。片側が空なら正重みのもとで質問不要。どちらかの符号が0なら候補は同点。S と T が補集合なら2行目は同じ H,L 比較で、複数の比較に使い回せる。

    auto [part, residual] = ahc::balance::two_bin_squared_contrasts(H,L,U,S,T);
    int s = compare(part[0],part[1]); // 空・重複は呼出側で処理
    int cmp = s ? s*compare(residual[0],residual[1]) : 0; // +: Sの二乗和が大きい

- 通常の重さ比較の結合だけで、物差しや重複アイテムは不要。両候補で同じ区画に属する品々は2行目にだけ現れる。
- AHC025 の ../windows.inc の window_compare で実際に使った同じ式。候補が変えるのは2袋のみ。複数袋同時変更・集計の違う目的にはそのまま使わない。
- g++ -std=gnu++23 -O2 test.cpp -o /tmp/partition_test && /tmp/partition_test で30万の独立二乗和比較。提出先ライブラリへ昇格したわけではない。
