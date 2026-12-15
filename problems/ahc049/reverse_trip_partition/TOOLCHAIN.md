# 検証環境

- Linux x86-64 / AMD EPYC 9V74、CPU 7に固定。GNU g++ Debian 14.2.0-19、Rust 1.100.0。比較はケース・腕とも直列で、腕の起動順をケースごとにローテート。
- 単一GNU C++23。ソース先頭の GCC O3。裸ビルドは追加フラグなし。実験の -D は腕・ログの選択のみで、命令セット変更、fast-math、追加リンク条件なし。
- 公式ツールは cargo build --locked --release --bin gen --bin vis、ZIP SHA-256 6a76f776bfe8c8ebd9f909afdb23149c6fbcd9a38922edb9d0c9a1a70ac39ecc。
- wall_s はソルバのプロセス起動から出力終了まで。公式visの採点とPythonの独立再生は別。探索の時刻打ち切りがあるため、別CPUで末尾の探索回数が変わり得る。メモリ外部実測は未取得。
