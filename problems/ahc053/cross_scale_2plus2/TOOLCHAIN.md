# 検証環境

- Linux x86-64、AMD EPYC 9V74、CPU 7固定、GNU g++ Debian 14.2.0-19、Rust 1.100.0。C++23単一ファイル。ソース先頭GCC O3、外部の最適化・特定CPU命令セット指定・リンク条件は不要。実験の-Dは腕・ログ選択のみ。
- 公式ZIP SHA-256 aa3f21701a4e4c881e1bab6961cc4e1276a8e9df8821c96d13c3b4cd060ee04b。公式Rust gen/testerの無変更locked release build。
- secondsは公式tester起動から終了まで（独立再計算は含まない）。比較は直列、実行順を入力ごとにローテート。内部時刻により終盤の探索数が変動し得る。メモリ外部実測なし。
