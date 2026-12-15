# 検証環境

- Linux x86-64、AMD EPYC 9V74、CPU 7固定、GNU g++ Debian 14.2.0-19、Rust 1.100.0。GNU C++23単一ファイル、ソース先頭GCC O3、外部の最適化・CPU命令セット・リンク条件なし。比較の-Dは腕／ログの切替のみ。
- 公式ZIP SHA-256 aa3f21701a4e4c881e1bab6961cc4e1276a8e9df8821c96d13c3b4cd060ee04b。公式Rust tester・genは locked release build、無変更。
- secondsはtester起動から終了まで。独立検算時間は含まない。全比較を直列、腕の起動順をケースごとに交替。ソルバは内部時計で終了するためCPU等で探索量や最終点は変動し得る。メモリ外部実測なし。
