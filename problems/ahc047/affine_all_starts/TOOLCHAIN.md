# 検証環境

- Linux x86-64、AMD EPYC 9V74、CPU 7 に固定。g++ Debian 14.2.0-19、Rust 1.100.0、Python / NumPy 2.3.5。実行は常にケース・腕とも直列、測定順はケースごとにローテート。独立採点のBLASは1スレッド。
- C++23単体、ソース冒頭の GCC O3。裸ビルドは追加指定なし。実験の腕選択・比較ログだけに -D。fast-math・命令セット指定なし。
- 公式ツール: cargo build --locked --release --bin gen --bin vis。ZIP SHA-256 f02fae4dd6f9a811d269e28e4338d349ded5e7bb2539a6fea21b568a48ef223c。
- ケースごとのwall_sに含めたのはソルバの起動から退場まで。公式visや独立NumPy検証は後から行い、ソルバ時間に含まない。期限付きの探索であるため、別計算機で終端近くの探索数・点が変わることがある。メモリ実測は未取得。
