# 検証環境

- Linux x86-64のクラウドCPU、g++ Debian 14.2.0-19、Rust 1.100.0。CPU 7 に固定、採点はケース・腕とも直列。腕の順序はケースごとにローテート。
- GNU g++ `-std=c++23` と本体内の `#pragma GCC optimize("O3")`。裸ビルドは追加フラグなし。診断版の `-D` は腕の選択・計測専用。CPU命令セット指定、fast-math、外部リンク条件なし。
- 公式 v2: `cargo build --locked --release --bin gen --bin tester`。ZIP SHA-256 `dfaab9fa13032ab4fd60211ac9194dbdfbaa416e0799d834bb75ac4551e47e03`。旧公式シード SHA-256 `e4cb8e03f20f6a97dd082c75ad60cc31447bd24b5b3ebe5e64af4ac28712b618`。
- `wall_s` は公式Rustテスタ起動からソルバの対話・退場までの壁時間。独立Pythonジャッジは別に実行し、この時間には入れない。メモリ実測は未採取。主要配列は都市数の二乗の距離・証明索引、問い合わせサイズは15以下。
- stressのみ公式CLIでM・L・Wを固定。設定は再現スクリプト参照。
