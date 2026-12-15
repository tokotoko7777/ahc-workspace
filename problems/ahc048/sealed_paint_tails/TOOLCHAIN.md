# 検証環境

- Linux x86-64 / AMD EPYC 9V74、CPU 7に固定して直列測定。ケースごとに腕の順序をローテート。g++ Debian14.2.0-19、Rust 1.100.0。
- C++23、最適化はソース内の GCC O3。通常ビルドでは追加フラグなし。実験の -D は腕選択・ログ専用。fast-math・CPU固有命令セット指定・リンク条件なし。
- 公式ZIP SHA-256 109dae9526eb761204d32060e6c8ef791688809be9eea5d1d9821ff1e5c402eb。cargo build --locked --release --bin gen --bin vis。
- wall_s は解答プログラムの起動から終了まで。公式visと独立Pythonの再生は後で行い、wall_sには含まない。探索を時刻で打ち切るため実行する方針数が環境で変わり得る。メモリ外部実測は未取得。
