# 検証環境
- Linux x86-64、AMD EPYC 9V74、CPU 7固定。GNU g++ Debian 14.2.0-19、Rust 1.100.0。ソース冒頭のGCC O3、通常の `g++ -std=c++23`。実験の `-D` は腕／診断の選択、追加の最適化・CPU命令セット・リンク条件は不要。
- 公式ZIP SHA-256 `7b6401fb897b9f6909934ebf41a802600c73c74c2cb8999d417fa00701daa054`。同梱ツールを `cargo build --locked --release --bin gen --bin vis`、公式ソース無変更。独立採点にはPython標準のFractionを使用。
- elapsedはソルバ起動から出力まで。採点と独立リプレイの時間は含まない。CPUを固定し、全比較を順次・腕順ローテーションで実行。時間制限で探索回数が揺れるため、別環境で一部スコアは変動し得る。メモリ外部実測なし。
