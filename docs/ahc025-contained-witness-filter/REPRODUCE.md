# 再現メモ

C++23単体を GCC 14.2 でコンパイル。SHA-256 固定値は speed-freeze-sha256.txt。コンパイルを行う作業ディレクトリ、ソースbasenameや環境が異なると実行ファイルSHAが変わる場合があるので、正式バイナリの検証は凍結された同一実行ファイルを優先する。正式元は [前回の監査](https://github.com/tokotoko7777/ahc-workspace/tree/a65365443aed558de5a7f8f1a8f68f4bf57967c1/docs/ahc025-skip-impossible-probe)。公式ツールをビルドして、old は前回凍結版、new は今回の凍結版。TOOL は公式Rustのツールディレクトリ、ORIGINAL は再生成した真正5,000入力、ARCHIVE は公式数値の scores/seeds/inputs/ranks、OLD_AUDIT は前回の全個票、EXCLUDED は公式5,000 seed のテキスト。ファイルの真正性検証は前回出典と今回の audit スクリプトで行う。

    python3 -B speed_gate.py "$TOOL" "$EXCLUDED" ./old ./new speed-verification --core 1
    python3 -B speed_formal_meta.py "$OLD_AUDIT" "$ORIGINAL" original-inputs.csv
    python3 -B speed_formal.py "$TOOL" "$ORIGINAL" original-inputs.csv ./old ./new \
        "$OLD_AUDIT" ./formal speed-gate-summary.txt --cores 1 5 6 7 8
    python3 -B speed_audit.py "$ARCHIVE" "$ORIGINAL" "$OLD_AUDIT" ./formal ./audit
    python3 -B speed_audit_reference.py "$ARCHIVE/scores" ./audit --out decimal-reference.json
    sha256sum -c SHA256SUMS

speed_gate.py は今回だけの namespace から生成し、比較には同じseed・同じ入力を使う。調整選定に使った公式生成seedとは独立。validation/heldout/*-seeds.csv は生成元と入力の照合、CSV4本は対話ハッシュ・スコア・時刻。validation/original/cases-*.csv は本番5,000件の旧・新公式値／対話SHA／順位中間値。validation/shard-hashes は公式Rustの新スコアおよび元の検証済み旧値に対する250件再生単位。今回の本番監査では旧アームを新たに同時再実行せず、その固定個票を保持した。固定の計算速度のみ別の1コア交互試験で比較し、並列本番と以前の速度を直接比べない。

本番順位点はアーカイブの検証済み絶対点から、1085名に片方だけを追加し全人を1086名へ揃え、各ケースごとに半同順位と10^8を整数で丸めて和を取る。独立に Decimal と二分探索で同じケース点を照合。失敗した参加者は比較対象より下だが分母に残る。前回の1位元の値を再構成しつつ、今回の追加基準では旧も新も 10位相当。外部提出ではない。

開発で速度を余分な構造へ使った枝は experiments、証明用に生成する単一ファイルは以下から再現できる。build_arms.py はエンジンソースを GNU C++23 で同じ方法でコンパイルする。

    cd experiments
    cp ../incumbent.cpp .
    python3 -B build_exact_dual_quadrants.py
    python3 -B build_aggregate_update.py
    python3 -B build_recent_filter.py
    python3 -B build_more_pairs.py
    python3 -B build_distinct_shortlist.py

先に pure candidate の速度採用と研究候補の得点を分ける。1ケース単位の実時間は環境の締切の影響を受けるため、スコアに使わないこと。
