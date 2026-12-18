# rankの小さいビット抽出と個数（汎用ライブラリ提案・main未変更）

立っているビットを下位から0番目として番号を返す。`bit_select32(mask,rank)` と `bit_select64` はそれぞれ0–31／0–63。`bit_select128(low,high,rank)` の0–63はlow、64–127はhighで、`__int128` を必要としない。空や立っている個数を越すrankではそれぞれ32、64、128。「値が0」のマスと「空」を取り違えない。rankはunsigned、負を渡す意味はなく、unsignedへ変換された範囲外は末端値。個数は `bit_count32/64`。GNU C++17/23、不安全なctz(0)や追加CPU命令指定なし。

例：`bit_select128((1ULL<<63)|(1ULL<<5),1,2)` は64、同じマスクでrank=3は128。小さいrankなら順に低位を消し、先頭だけなら直接選ぶ。大きなrankを大量に求める用途に最速とは主張しない。命令が利用できる機械は `std::popcount` や組込関数の方が速い場合がある。

~~~bash
g++ -std=c++17 -O2 example.cpp -o /tmp/bit_rank_example && /tmp/bit_rank_example
g++ -std=c++23 -O2 tests.cpp -o /tmp/bit_rank_tests && /tmp/bit_rank_tests
~~~

AHC061の研究 `rank0.cpp` で同じrank0と個数の算術を `Problem::select / pop64` に試した。`opponent_for` の確率と乱数抽出で個数を共有するのは問題側の変更で、この汎用品には含めない。10×10盤の有効マスク、相手の合法性、確率、乱数も別。既使用guard −4.02%／別pilot −4.75% のソルバCPUは**このAHCの三変更の合算**で、汎用ヘッダ単体の一般速度ではない。常時バイト累積法はこの分布で遅く不採用。元ソルバ一括差替え、本番の点や順位の更新は行わない。
