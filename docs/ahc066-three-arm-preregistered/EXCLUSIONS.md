# AHC066：既出入力の除外台帳（実入力を開かない集計）

[3腕の事前登録](THREE_ARM_PROTOCOL.md)で使う既存履歴のスナップショット。ローカル検証やランキングの成果ではなく、**どこまで重複を除外できるか**の棚卸し。Gitの [research/ahc-playbook @ b0f5eebb…](https://github.com/tokotoko7777/ahc-workspace/tree/b0f5eebb5d24ba9a0d919cad9127a089b804d6e1) および4関連枝とmainの指定位置、既存Libraryの3つの公開研究アーカイブから、CSVのseed・raw input SHAと明示的な名簿だけを使用。ケース本文・上位者の解法・出力本文・点数は開いていない。

|区分|seed|raw入力SHA|対応|
|---|---:|---:|---|
|真正公式システムテスト|2,000|2,000|出力や点数を読まずに除外。旧2本と現行の3台帳が順序ごと一致。公式公開seedテキストのSHAも全行・LF末尾付きで一致。|
|既出非正式の開発・旧holdout・固定作業|567|403|旧研究にもとづく明示seedはすべて除外。生SHA不足164は下記。|
|うち旧開発（swap6を含む）／旧holdout／固定仕事|279／276／12|207／196／0|過去のholdoutは今回のholdoutに再使用しない。|
|先行研究の数字ガード0–999|追加1,000|0|予約した数値範囲。公式配布入力の種番号や1,000ケースと見なさない。|
|seedなしの既出人工|0|追加1|swapの別toy台帳に残った入力SHAを安全側で追加。|
|除外集合の和集合|**3,567**|**2,404**|数値・SHAとも重複除去済み、出典間の競合0。|

### 欠損と取り違え防止

- SHAが無い164 = 初期実験56、幾何辞書56、joint-order-v2 40、semantic atlasの固定仕事12。各seed値は確定し数値では除外済み。入力バイトの重複までは否定できない。将来別承認があれば、当時と同一の公式Gen資産でこの既知seedのみを生成してSHAを補う（ソルバ不要）。今回はしない。固定仕事CSVのうちseedがない比較明細4点は、点数からseedやSHAを推測していない。先行 `prior-excluded-066.txt` の1,561は、正式・後続のswap6を含まない旧seed561＋数字ガード1,000から完全再構成できた。
- 公式ツールに含まれる公開サンプル／配布テストの全数・seed→バイトSHA対応は、今回の自作台帳に見当たらない。コンテストの公開採点ケース数50とは区別する。現状は**完全な未使用認証ではない**。公開入力を代用するなら過去使用未確認の開発専用で、正式・未使用の判定には供さない。今回のどの入力集合にも持ち込んでいない。
- `snapshot/SWAP_DEV_ONLY.csv` は [swap-windowの6既出開発入力](https://github.com/tokotoko7777/ahc-workspace/tree/b0f5eebb5d24ba9a0d919cad9127a089b804d6e1/docs/ahc066-swap-window/results) と二つの保護版の12捕捉ハッシュだけを分離したもの。入力のseed・SHAとも正式や他の旧開発/holdoutと重複0。 `captured_formalbest_sha` の `formalbest` は捕捉した**ソルバの版名**で、入力の正式属性ではない。原本のtar/JSONLが既存だが、集計では入力・出力の実体を抽出していない。再利用しても既出開発の診断に限り、24件の名簿には入れない。

### 再現

`snapshot/EXCLUDED_SEEDS.txt` と `snapshot/EXCLUDED_RAW_INPUT_SHA256.txt` が生成前／生成後に照合するブロックリスト。 `NONFORMAL_INPUT_LEDGER.csv` は由来のある567のみ、`SEED_ONLY_MISSING_RAW_SHA.txt` はSHAの欠け164のみ。 `GIT_LEDGER_METADATA.json` はGit commit・blob・必要な欄だけを固定。既存のLibrary 3包に含まれる台帳126点のGit blob SHA1も、指定された Git tree と全て一致した。アーカイブ全体のSHA-256はコレクター冒頭の定数で照合。Pythonの整数と文字列で u64 を保持し、JavaScript数値への丸めやケース番号をseedとみなす補完はしていない。

~~~bash
sha256sum -c FINAL_SHA256SUMS
python3 -B collect_exclusions.py /path/to/three-exact-existing-archives GIT_LEDGER_METADATA.json /tmp/ahc066-snapshot-new
diff -r snapshot /tmp/ahc066-snapshot-new
~~~

許可されたマニフェストとCSV部分のみを読む。生成・外部提出・自然/公式のソルバ実行・本番と過去holdoutの本文読取り・新規採点はゼロ。

