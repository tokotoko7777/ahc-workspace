# AHC072: 既出開発の原入力と捕捉旧stdoutの所在（アーカイブ目録のみ）

対象は shared-relay の既出調整済み通常6＋長4。別世代も新しい20件も追加しない。入力SHAと旧stdout SHAの [固定台帳](DEV_REFERENCE_META.tsv) は前段の両メタを保存したもの。今回取得した圧縮ファイルは全体をハッシュし、tarヘッダから役割を特定できるメンバー名だけを突き合わせた。各メンバーの抽出、入力やstdoutの内容読解、個別内容SHAの計算、保留の解釈、生成、ソルバ、採点、比較計時はしていない。

| アーカイブ | 元入力メンバー | 捕捉旧stdoutメンバー | 両方 |
|---|---:|---:|---:|
| Git shared-relay 固定版 | 0/10 | 10/10 | 0/10 |
| Library 保護版の発表アーカイブ v0 | 0/10 | 0/10 | 0/10 |

Gitは固定枝head `8eaf89dd851c81c736553c97928a40b688cac77e` の [成果アーカイブ](https://github.com/tokotoko7777/ahc-workspace/blob/8eaf89dd851c81c736553c97928a40b688cac77e/docs/ahc072-shared-relay/results/outputs-and-traces.tar.gz)。最初の記録コミットは `f7c8295655e8a89811772674c8ee7697b9be18d3`（2026-12-17 07:28:27 UTC）。全体SHA-256 `b54e5c08e2b9b2f4382cd85e88565241221bba847366af4e1dafdb2ad34aa018`、26,737 bytesで公開されたチェックサムと一致。70正規ファイル。旧stdoutは `reference/ordinary-0000.out`〜`0005.out`、`reference/long-0000.out`〜`0003.out` のすべてが正規メンバー。元入力の期待名 `fresh/{ordinary,long}/in/NNNN.txt` はどれも無い。collectorで既知の役割別パス以外、たとえば名前の末尾が `0000.txt` だけ一致するものは数えない。

Libraryはタイトル検索でshared-relayそのものに対応する版を発見できず。近い `ahc072-ordered-window-rejoin-20261216.tar.gz` v0（2026-12-15 22:29:58.124044 UTC作成）を解決し、1,540,236 bytes、取得物SHA-256 `35487f5d59a7a0a4b95561d3cefbcbea095af77de030361c3ba463c4e94ba2e2`（先行SHAとの照合ではなく取得物の計算）を確認。146ヘッダ（139正規ファイル、7ディレクトリ）。指定10に対する同じ役割の完全な末尾パスは見つからない。古い別solverのLibrary表題や、これら2つ以外の全てのアーカイブに同じ入力がないと主張するものではない。

**NO-GO。** 現在の10組は対応メタのみ確定。現物10組がないので発火を0件と書かず未判定。生成器から推定復元した入力や別時点の同名stdout、新seed、保留を代用しない。

## 原入力が戻った場合だけの作業枠（未実施）

10件分の入力原バイトと旧stdoutを新しい読み取り用データに分離し、固定台帳のSHA-256を各10本すべて確認。不足や不一致があればその時点で全体停止。すべて揃って親から実行許可があれば、旧ソルバ・採点器を動かさず、実際の塔順序・帰巣前耐荷・ID保存つきの独立な逐語再生で既出の同一stdoutを読む。同じ小窓でB固定/除去のA到達性、最大4空床qの可否、旧分割およびB非干渉、終端と後続の一致を記録するだけ。調整用の固定仕事であり、採用、順位、性能時計の判定にしない。

[メンバー目録](EXPECTED_MEMBERS.tsv)、[Git版ヘッダ読戻し](git-shared-relay-members.json)、[Library版ヘッダ読戻し](library-v0-members.json)。手順は `inspect_member_names.py`。整合検査は `sha256sum -c SHA256SUMS`。元圧縮物自体とケース明細はここには入れていない。
