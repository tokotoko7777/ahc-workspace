# AHC045 開発アーカイブ: 版と最終出力のメタ照合

`AHC045-20261217-flow-development.tar.gz`、19,641,420 B、SHA-256 `b481ab2fd340ff60b11e0c9e4795f6e69335109daa927e9497fa1b2d43521688`。開発保存の過去出力と入力メタを調べるもので、公式採点・ソルバ・新規生成・計時・順位再評価ではない。**対話、入力、ソースの本文をいずれも開いていない。**

## 62位相当本体の開発保存がある

[62位版の公開凍結](https://github.com/tokotoko7777/ahc-workspace/blob/d64bdc0e74bd6b3138b647f9299aec7f870fa5ea/docs/ahc045-query-flow/checkpoints/frozen.sha256) の `bin/triple` と `bin/nominee` は `3a7c148c19a90430941dc8fa7c35b04c01d818382531742faa2136a8ac74967d`。4開発 split の `run.json` にある `triple` がこれと完全一致し、公式テスタと時計ラッパの記録SHAも公開凍結と同じ。アーカイブ自身の `SNAPSHOT.sha256` も `src/triple.cpp`／`src/nominee.cpp` と公開ソース `6f5e8ce44d5d88474de6b424514e6709e328abf8e949ad6df9157781933be5db` の同じSHAを記録する。アーカイブ内ソース本文を独立再ハッシュしたという意味ではない。既存影オプションのファイルは別で、照合対象は `triple` 本体の `out.gz` 名だけ。

| 開発 split | 現62位と同じ実行体の行 | L≥5 & 既存末尾の後でQ残1以上 | 同条件で残ちょうど1 |
|---|---:|---:|---:|
| q3-v3_nat（既出の開発自然） | 18 | 3 | 0 |
| q3-v3_balanced | 7 | 0 | 0 |
| q3-v3_pack | 7 | 5 | 0 |
| q3-v3_thin | 7 | 0 | 0 |
| **計** | **39** | **8** | **0** |

39入力SHAは全部異なる。L≥5は29/39、Lを問わない残1以上は15/39、残ちょうど1は6/39（全てL<5）。39/39で `late`、`final==queries`、開発manifestのQ、`output_sha/query_hash/group_hash`、実測の出力メンバー名と圧縮メンバーハッシュの記録あり。出力本文は開けず、非圧縮の `output_sha` および圧縮メンバーの実バイト単位照合は後段。**構造・比較・時間の観測はまだ0件**。3,000件のうちメタ条件だけで上限だった580件と、この既出開発の8件は別母集団。

前駆を混ぜない。[64位版の公開凍結](https://github.com/tokotoko7777/ahc-workspace/blob/35c008e336bd97cca2a48d0305b3ead4997e3117/docs/ahc045-early-query-budget/checkpoints/frozen.sha256) のソース `82168da440d31b60f784c30980e011766f89a11beb83d918a20c95ecf3ab606d` と同じソースを持つ query-flow `base` の署名一致は163行（64位版の当時の正式実行体とは違う）。ほか `far` 193行、`recut` 39行、その他の開発腕もある。腕名だけで版を代入しない。試行以下はメタ上の識別であって結果比較ではない。

## 証拠の範囲と再現

- 3,350メンバー名うちアーカイブの `SNAPSHOT.sha256` 以外の3,349名は全て署名目録通り。許可した本文は `evidence/raw/*/run.json` 26、`evidence/results/*.csv` 26、`evidence/dev/*/manifest.json` 23、署名目録1だけ。目録にある上記75件はSHA一致、run→manifestは26/26（17種類）。出力メンバー、問い合わせ内容、ケースは名前または要約欄だけで確認した。
- 1,377集約行で全て出力／ログメンバーが対応、各SHA欄、Q、`final==queries` が確認できた。`late` が有効なのは1,214行、現行39行は全有効。メンバー名の総数はout/log各1,380であり、集約行に結合できない各3メンバーは除外。前駆版を含む全行の割合は現行版の適格率ではない。個別スコアは使っていない。
- 対象2開発splitのmanifest は `N/M/Q/L/W/seed/sha256` を収めるが公開矩形・G・真座標は入らない。目録上、両splitにはmanifestしかなく、当時のランナーが開くはずの `dev/<split>/in/<case>.txt` も未収録。別で署名一致する既出入力が必要。**このtarだけで確実にできる次段は、許可後の最終木・候補形状の集計まで**。真値評価と一問効果は不明。

```sh
python3 inspect_ahc045_flow_development_metadata.py "$DEVELOPMENT_TAR" > meta.json
sha256sum meta.json
```

Python 3.11以上、標準ライブラリ。完全な読み取り出力 replay JSON は 94,533 B、SHA-256 `63bf49053246241d7f66bfd3ff8e4082a2321cbffa874ead50bc67d130031e04`。この掲載用ステージは集約と現行39行を保存し、過去出力など大きな原本は複製しない。
