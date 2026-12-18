# 整数区間サンプリング：丸めで末尾に落ちた場合の修正

[元の速度提案](../masked-weighted-intervals/LIBRARY_PROPOSAL.md)とは別の正しさ修正。GCC・binary64で、累積質量の丸めにより最後の比較を通り抜けることがある。従来は末尾の座標を返すため、そこの計算上の質量がアンダーフローで0でも、そこを引いてしまった。失敗時だけ逆順に走査し、計算上の質量が正の最後の区間の末尾を返す。通常経路の浮動小数演算とイベントの順序はそのまま。現行ソルバや過去の固定仕事結果には適用していない。

再現：beta=8、整数区間 [0,4]、[0,3]を98個と [1,1]・[2,3]・[1,3]。最高の `double` 乱数 `std::nextafter(1.0,0.0)` で旧4、新3。上端4094（マスク）／4095（整列へフォールバック）でも旧はその上端、新は3。一つ前の乱数では3のまま。β=0で実際に正の尾があるなら上端を返す。この修正は浮動小数点で表された支持集合の一貫性を守るもので、アンダーフローした理論確率を復元するものではない。

```sh
g++ -std=gnu++23 -O2 test_rounded_tail.cpp -o /tmp/test_rounded_tail && /tmp/test_rounded_tail
g++ -std=gnu++23 -O2 test_boundary.cpp -o /tmp/test_interval_boundary && /tmp/test_interval_boundary
g++ -std=gnu++23 -O2 test_masked_intervals.cpp -o /tmp/test_interval_sweep && /tmp/test_interval_sweep
```

GNU C++23で `-O0` と `-O2` の両方にて決定的再現と48,000個の上端近傍の支持集合照合。既存人工テストでも125区間の境界分解／320標本、2,354,937区間要素／120,000標本一致。新しい速度測定としては扱わない。提出・main変更なし。
