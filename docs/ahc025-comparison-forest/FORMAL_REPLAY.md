# AHC025 復元版：同じ本番5,000件の完全再計算

元の研究ソース（SHA 74e668a1…27957）の結果は OBSERVED.md。実行環境切替でソースのバイトと作業台帳を失った。復元版（SHA-256 96771545bc5272a2795e25c48d018caa24b78566049edead41470b1a385fa677）は別ソースだが、正しい元本番データで次の集計、層別成績、勝敗を完全に再現した。

|指標|前回旧版|復元版|
|---|---:|---:|
|5,000件・同一1,086人の順位点|394,266,344,382|**470,959,116,104**|
|仮想順位|195位|**26位**|
|同条件の首位 eijirou|492,836,602,375|492,740,838,103|
|首位との差|98,570,257,993|21,781,721,999|
|絶対費用|9,742,497,996|1,704,654,479|

公式公開の1,085参加者に各版を別々に加えて1,086名で採点。各ケース順位に同点は半分、係数10^8を個別に丸める。公式元首位492,832,027,444も再現。AtCoderに新規提出した順位ではなく、1位は未達。

低Q756は747勝9敗（首位差1,467,863,730）、中Q2,172は2,159勝13敗（差3,758,747,748）、高Q2,072は全対話出力ハッシュ同一（差16,555,110,521）。全体2,906勝2,072同22敗。復元版の絶対費用で同ケースの首位を上回ったケースは1,061。旧版は前回本番5,000の対話SHAすべてと照合した。失われた元の候補の各ケース出力ハッシュまで同一とは主張しない。

復元版は独立ライブの両腕10,000出力で物理Q回・改行・フラッシュ・互いに素な集合・合法な最終割当を確認。最高1.1755696秒。最初の凍結版に加え、復元版も署名照合済み公式Rust genと公式testerで独立再実行した。生成入力5,000件すべてのSHA、旧・復元の合計10,000件すべての対話SHAと絶対点が独立ライブと完全一致。公式tester込み最大は復元1.1252746秒・旧1.1049047秒。

## 原本と再現

- 公式シード・公式入力目録・公開採点CSV・公式結果JSON・公式Rust ZIPはいずれも公式SHA一致。公開資料アーカイブ SHA 06485bf2b526e79e372c0790429b90184747677c7e0b5c89fe0cf5a1a16d306d。
- 入力生成の別パック SHA 033e36eb227f11768d6ab76c6517837f0314e5317814027284d2d0fd65a0ad9a。公開された生成法のC++移植で再生成した入力は、前回公式生成器による各ケースSHAおよび連結SHA b62d14f9d307992485fc99877aec2444c08b4ebff4e05ecb510940fcd552037e と全5,000件一致。
- 過去の自作コミット 0debe85b173a2a936e4c8beddaf62f1a151ee26f の docs/ahc025-online-comparison-moments/results/authentic/cases-*.csv をファイル順連結した SHA 49707af1531bc0f23d51cf5a5d384d9fa4f8f986d808c26fa5dc6132656db285。旧版の参照。参加者のコード・解説・提出は不使用。過去の本番は設計・調整に使わない。

    g++ -std=gnu++23 incumbent.cpp -o incumbent
    g++ -std=gnu++23 candidate_reconstructed.cpp -o recovered
    python3 -B replay_authentic_independent.py original prior ./incumbent ./recovered replay --jobs 7
    python3 -B convert_recovery_replay.py replay replay/paired
    python3 -B audit_reconstruction.py official-public original prior replay/paired audit

originalは別パックの再生成入力、priorはピンの数値ケース明細、official-publicは上記公式公開資料パック。前回ゲートは未使用228件で224勝4敗、復元版の合成24は別の補助試験。

公式Rust追試の再現: 公式toolsディレクトリで cargo build --release --locked --bin gen --bin tester。公式genに公式seedsを渡す。次に以下。

    python3 -B official_rust_crosscheck.py /path/to/official/tools original ./recovered ./incumbent replay rust-check --jobs 7

比較順位の別実装の検算 (Decimal、全参加者別再集計):

    python3 -B audit_reference.py official-public/scores audit
