# AHC045 8時間枠・第1チェックポイント（2026-12-18）

保護版は [本番同条件3,000件の62位相当](https://github.com/tokotoko7777/ahc-workspace/tree/8eaf89dd851c81c736553c97928a40b688cac77e/docs/ahc045-query-flow) の 2,390,046,175,386。首位 2,988,855,588,054。ここでは公式最終ケース・順位を更新していない。旧解答・mainはそのまま。

(1) 前半に得た木から定員どおりの2〜4群を切り出す。切断辺を旧群の間で読んでも木になる場合しか採らず、局所の真の合計が悪化しない。前半質問は追加しない。使用済み自然18＋少L7の25件で公式テスタと独立採点が3腕全75対話一致。道路長は旧5,667,463、候補5,672,337（+0.086%悪化）、計算だけの影5,643,312。自然18で候補は旧より-0.309%だったが影に+0.250%で負け、少Lで旧より+0.798%。候補の発火は1件2操作で局所の真の短縮832、追加解放枠0。壁時計の対話差は構造の効果に含めない。時刻摂動を消した別の論理時計の三腕は、このファイルの固定後も継続し、結果を別成果に追記する。事前基準不通過のため不採用。

(2) 同じ完成対話からペア＋単独の既知の辺比較を抽出し、割当を最短増加路で解く。真値は応答復元・最終照合だけ。25件の既存9,893質問を変えずに211短縮（2件）。2ペアまでの強い改善も211、全体マッチングの追加利益なし。

(3) 大群の同じ完成対話から「辺 f が x より先、x が旧辺 e より先」を合成する。f が出力木で e のカットをまたぐ場合だけ合法かつ真の非悪化。25件で直接版25万／100万確認枠、2段版25万枠とも短縮0。既存割当の真のMSTでは5,126,872（−9.54%）、大群の真MST辺のうち既に応答に出たのは11,178/13,778。観測済みの辺が多くても、どれを採るかの証拠と重み推定は別問題。定員無視の最安森3,561,900は到達点でなく下界。

次は低L大群の同じ候補窓で既知の連結成分を結ぶ質問を優先し、さらに複数群をまとめた領域を、木の定員制約付きカットとしてDPで解く。ケースは公開のパラメータで選び、使用済みと未使用を区別。

## 再現

- [公式問題](https://atcoder.jp/contests/ahc045/tasks/ahc045_a)・[公式v2 ZIP](https://img.atcoder.jp/ahc045/jOO09LxU_v2.zip)、SHA256 `dfaab9fa13032ab4fd60211ac9194dbdfbaa416e0799d834bb75ac4551e47e03`。Cargo.lockを変えず `cargo build --release --locked --bins`（確認Rust 1.100.0）。再現用フォルダで `materials/tools/target/release/gen`・`tester` として用意。
- `base.cpp` は保護版の [nominee.cpp](https://github.com/tokotoko7777/ahc-workspace/blob/8eaf89dd851c81c736553c97928a40b688cac77e/docs/ahc045-query-flow/src/nominee.cpp)、SHA256 `6f5e8ce44d5d88474de6b424514e6709e328abf8e949ad6df9157781933be5db`。このフォルダの配布資料を展開し、その作業フォルダを ROOT に。
- `python3 prepare_used.py "$ROOT"` が過去使用済みマニフェストから25件だけを生成し、各入力SHA一致を要求。元の比較の前に候補・計算だけ影・基準を `make_recut.py` で再現（モード1／2）し、GNU C++23の最適化プラグマはコード冒頭に保持。
- `cp independent.py "$ROOT/evidence/tests/"`（フォルダは生成スクリプトで作る）。`g++ -std=gnu++23 solver_time.cpp -o "$ROOT/solver_time"`。調査腕は `g++ -std=gnu++23 -DQFLOW_AUDIT -DEARLY_RECUT_DIAG candidate.cpp -o candidate`、影も同様、保護版は同じ診断フラグで `base`。候補の提出用単体ビルド `g++ -std=gnu++23 candidate.cpp -o candidate_prod` も確認済み。
- `python3 compare_locked_v1.py "$ROOT" "$BENCH_LOCK" --cpu 6 --out rerun-wall`。単独コアで共有ロックを使用。時刻依存でファイルの完全一致は要求できないが、正確な確認には `saved_timed_dialogues.tar.gz` を展開して過去の公式スコア・対話を再生する。
- `g++ -std=gnu++23 ordinal_closure.cpp -o ordinal_closure`。保存した固定の旧対話を `saved` に展開後、`python3 matching_tape.py "$ROOT" saved pair.json` と `python3 replay_large_cuts.py "$ROOT" saved ./ordinal_closure closure.json`。候補選定以外で真値を使う箇所をコードで分離している。

