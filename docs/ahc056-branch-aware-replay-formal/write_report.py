import json,sys
from pathlib import Path
p=Path(sys.argv[1])
s=json.loads((p/'audit/summary.json').read_text())
v=json.loads((p/'runtime/serial-summary.json').read_text())
b=s['basis'];r=s['raw'];x=b['new'];y=b['old'];z=b['archived_old']
score=lambda d,k:d['own_scores_referenced_without_joint_insertion'][k]
q=s['comparisons'].get('new',{})
assert r['old']['legal']==r['new']['legal']==2000
assert r['old']['under_two']==r['new']['under_two']==2000
txt=f"""# AHC056：最短分岐の数手再利用、本番同一2,000件の正式ローカル監査

凍結候補は **{score(x,'new'):,}点・{x['rank_of_single_variant'][0]}位相当**。同じ歴史1,105人に一人ずつ加えると、従来の検証済み54位相当版は **{score(z,'archived_old'):,}点・{z['rank_of_single_variant'][0]}位相当**、今回同じソースで再実行した旧版は **{score(y,'old'):,}点・{y['rank_of_single_variant'][0]}位相当**。首位saharanは新候補と同じ基準で **{x['saharan_value']:,}点**、差 **{s['new_common_gap_to_saharan']:,}点**。首位には未達。AtCoderへの提出ではない。

前回 [公式同一監査付き54位相当](https://github.com/tokotoko7777/ahc-workspace/tree/f89e28ae983b93d55022b1a0560af12c3bc74433/docs/ahc056-short-rule-replay) の既定を比較用に保護した。新規自然40＋長経路24の [事前ゲート](HOLDOUT_GATE.md) を通過し、以下のソースを固定した後に本番入力を開いた。この監査で候補は変更していない。 正式監査は指定された保存版そのものとの比較であり、追加探索枠は旧版165ms・全体1,560ms、新版255ms・全体1,660ms。等時間の旧増量対照は新規保留の比較で別に実施し、この監査の歴史順位には加えていない。

- 新: {s['new_source']}
- 旧: {s['archived_old_source']}
- 公式入力をファイル順に連結したSHA-256: {s['input_order_sha256']}
- [公式問題](https://atcoder.jp/contests/ahc056/tasks/ahc056_a) / [公式ケース別採点結果](https://img.atcoder.jp/ahc_standings/ahc056/result.csv) / [照合した出典](OFFICIAL_EVIDENCE.md) / [今回の順位メタデータの差](RESULTS_PROVENANCE.md)

## 同じ物差し
本番seed、ケース対応CSV、ケース別絶対点行列は以前のSHAに完全一致。公式genの2,000ケースの順序と入力連結SHAも以前と一致。候補を旧版と同時に順位表に入れず、各候補について元の1,105人＋その候補だけで各ケース最小値を求めた。さらに相対比較用に、同じケース最小値で旧・新・首位をそれぞれ採点した。各ケースの round(10^9×ケース最小絶対点/(C+Q)) は正値の半端を切り上げて整数集計。不成功は相対点0、ケース最小の対象外。同点者を加えて順位をいたずらにずらさない。

| ケース別基準 | 最小値更新件数 | 保存済み旧 | 今回再実行した旧 | 今回新 | 首位 saharan |
|---|---:|---:|---:|---:|---:|
| 過去参加者のみ | {b['archive']['updated_cases']} | {score(b['archive'],'archived_old'):,} | {score(b['archive'],'old'):,} | {score(b['archive'],'new'):,} | {b['archive']['saharan_value']:,} |
| 過去参加者＋保存済み旧のみ | {z['updated_cases']} | {score(z,'archived_old'):,} | {score(z,'old'):,} | {score(z,'new'):,} | {z['saharan_value']:,} |
| 過去参加者＋再実行旧のみ | {y['updated_cases']} | {score(y,'archived_old'):,} | {score(y,'old'):,} | {score(y,'new'):,} | {y['saharan_value']:,} |
| 過去参加者＋新のみ | {x['updated_cases']} | {score(x,'archived_old'):,} | {score(x,'old'):,} | {score(x,'new'):,} | {x['saharan_value']:,} |

この表の参照点を同時登録として順位に混ぜていない。新のケース最小値の物差しで、再実行した旧との差は **{s['new_common_delta_vs_rerun_old']:+,}点**、保存済み旧との差は **{s['new_common_delta_vs_archived_old']:+,}点**。スタンディングのJSONは前回取得版とSHAが違うが、今回も首位の名前・順位を確認した。採点に使う不変の3ファイルと分離し、JSONメタデータの差は丸め・条件の変更と解釈しない。

## 実行・合法性
| 固定版 | C+Q合計↓ | 色合計 | 状態合計 | 規則行合計 | 合法・制限内 | 最大壁時計 |
|---|---:|---:|---:|---:|---:|---:|
| 保存済み旧 | {r['archived_old']['total']:,} | 以前の記録 | 以前の記録 | 以前の記録 | 以前の正式検証 | 以前の正式検証 |
| 再実行した旧 | {r['old']['total']:,} | {r['old']['colors']:,} | {r['old']['states']:,} | {r['old']['rules']:,} | 2,000/2,000 | {r['old']['max_wall']:.6f}s |
| 新 | {r['new']['total']:,} | {r['new']['colors']:,} | {r['new']['states']:,} | {r['new']['rules']:,} | 2,000/2,000 | {r['new']['max_wall']:.6f}s |

今回の旧とのケース別比較は {q.get('wins',0):,}勝 {q.get('ties',0):,}分 {q.get('losses',0):,}敗、最悪の悪化 +{q.get('worst',0)}点。保存済みの旧と今回の旧はC+Qが同じケース {s['old_rerun_same_CQ_cases']:,}/2,000、出力バイトまで同じケース {s['old_rerun_output_sha_same']:,}/2,000。時計締切があるため同じソースでも探索件数は揺れる。この差は候補変更によるものと混同しない。

全4,000出力は公式visと独立実装で同じC+Q、全目標を順番に訪問し全件最短X。シャードごとにCPUを固定し、同じCPU上で旧新の順序を入力ごとに交替。上限2秒。順位集計とは別に、公開X上位12件＋seedの事前SHAで選んだ12件を単一コアで再走行した。最大壁時計は旧{v['old']['max_wall']:.6f}s／新{v['new']['max_wall']:.6f}s、合法・制限内は旧{v['old']['within_limit']}/24／新{v['new']['within_limit']}/24。これらの追加走行を順位に使っていない。

## 再現
- このパックと別のrawパックを展開し、このディレクトリで bash verify.sh ../ahc056-branch-aware-replay-formal-raw。全ファイル・全実動作・各ケース順位点・全参加者の順位再集計を照合。
- さらに NumPy の独立計算: python3 -B rank_vector.py ../ahc056-branch-aware-replay-formal-raw audit。
- 凍結版はそれぞれ g++ -std=gnu++23 source/old.cpp -o build/old と g++ -std=gnu++23 source/new.cpp -o build/new。コード内に最適化pragma。公式ツール版とSHAを official-tool-hashes.json に記載。
- 公式genから新規に実行する場合、公式seedを gen に渡して保存した CSV を formal-input-manifest.csv と照合。run_formal.sh に公式visと利用できるCPU番号を渡す。時計制限のため、別機で再度解いた出力バイトが全件一致することは前提としない。

他者のコード・解説・提出・個別ベンチ軌跡は未閲覧。Git書き込み・AtCoderへの送信なし。
"""
(p/'README.md').write_text(txt)
