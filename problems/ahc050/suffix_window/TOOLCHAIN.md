# 実験環境
- Linux x86-64、AMD EPYC 9V74、CPU 7に固定。GNU g++ Debian 14.2.0-19。公式のRustツールは cargo build --locked --release --bin gen --bin vis。LinuxでFontconfigの開発メタデータがない場合は実行用ライブラリがある状態で RUST_FONTCONFIG_DLOPEN=1 を利用しました。公式ソースの改変はありません。
- 通常選択・単体、腕と診断の切替のみ -D 使用。最適化の追加コンパイル指定は不要。ソース内の GCC O3、追加のCPU命令セット・fast-math・リンク条件なし。
- wall_sは各solverの起動からstdout/stderr取得まで。公式visと独立採点を含みません。ケース・腕を直列にし、ケースごとに腕の実行順を交替。制限付近では環境により探索回数・結果が変わる可能性があります。
