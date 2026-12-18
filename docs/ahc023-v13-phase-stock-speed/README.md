# AHC023 V13: 在庫採点の高速化、得点は既使用ケースのみ

暖機で使っていた厳密SSE2採点を本探索にも移した。収穫日Dの枠について、
植付閾値Pと作物のSの範囲を保ち、同じ開通暦には同じ整数を返す。
1つのDに各マスの枠は1個まで（入口を除く最大399）。
16ビットの適用条件に収まらない在庫、SSE2なしの環境などは、
従来と同じスカラー採点に戻る。最適化pragmaを含むC++23単一ファイルで、
CPU命令セットの指定やリンクフラグは追加不要。変更箇所は phase_scan.diff。

## 検証済みの結果

| 条件 | 結果 |
|---|---|
| 人工110盤・4腕 | 440合法、全行スカラー照合162,801回一致。固定仕事の出力byteと探索統計も一致 |
| 既使用dev2 8盤×2反復、10,000＋120,000手 | SIMDは16/16の対比で総CPU高速、合計−9.93%、中央値−10.32%。連結探索区間の合計−14.37%。16ビット化だけでは総CPU+1.90% |
| 既使用dev3 別8盤×2反復、同じ1,700ms | 連結探索5,418,496→6,592,768手（+21.67%）。得点14,065,375→14,083,050（+17,675、+0.12566%、12W4L）。最大1.715198秒、両腕32出力が公式＋独立一致 |

固定仕事は48出力のすべてで公式・独立一致、対応する同一入力の
出力SHAと採用統計がすべて完全一致した。体積（16ビット化）と
採点アルゴリズム（SSE2）を分けて測った。

同時間の得点差は1巡目+11,725、2巡目+5,950。元V3を同じ入力・同時間で
2回実行したA/A差は、ケース別中央値の絶対値975点、最大2,300点、
絶対値の合計8,375点、全8出力byteが別だった。これは
時計による探索経路の揺れで、未知データへの信頼区間ではない。
d3は合計−300、得点の事前目安+0.30%は超えなかったため、
**速度改善は確認済みだが、得点を理由にV3正式版は置き換えない**。
未使用や正式データは計測せず、順位の主張はしない。

## 旧ケースだけの再現

[公式問題文](https://atcoder.jp/contests/ahc023/tasks/asprocon10_a) の
ツールZIPを REPRODUCE_PINS.json のSHAと照合して取得し、
展開先で cargo build --release --locked。両開発コホートの16個の
入力は既使用のseedから公式genで再生成し、全raw SHA一致を別途確認済み。
本番seed、未使用seed、出力本文、バイナリは含めない。Python 3.9+、
追加パッケージなし。LinuxでCPUを固定するなら --cpu 8 などを追加。

~~~bash
mkdir -p run
python3 reproduce_phase_scan.py verify-package
python3 reproduce_phase_scan.py fixed   --gen /path/to/tools/target/release/gen   --vis /path/to/tools/target/release/vis --work run/fixed
python3 reproduce_phase_scan.py equal   --baseline /path/to/protected-v3/main.cpp   --gen /path/to/tools/target/release/gen   --vis /path/to/tools/target/release/vis --work run/equal
g++ -std=gnu++23 solver.cpp -o run/solver
~~~

固定仕事は出力の完全一致が期待値。同時間の得点や反復数は
ハードウェアと負荷で変わる。初回の測定と同一ホストを前提にしない。
各対応表は fixed_cases.csv・equal_cases.csv、
A/Aは A_A_VARIABILITY.json、
公式genから既使用入力を復元した照合は GENERATOR_REPLAY.json。
各実行が止まった場合はレシートを残し、部分的な比較は全数と呼ばない。
