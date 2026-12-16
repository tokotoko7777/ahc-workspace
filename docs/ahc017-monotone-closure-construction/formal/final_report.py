#!/usr/bin/env python3
"""Generate a short report only once all exact original case rows are present."""
import csv,json,sys
from pathlib import Path
root,report=map(Path,sys.argv[1:])
s=json.loads((root/'summary.json').read_text())
assert s['cases']==2000 and len(list(root.glob('cases-*.csv')))==20
assert s['winner'][0]=='bowwowforeach' and s['official_first']==1993227663417
assert s['new_minima']==s['new_minima_independently_checked']
base,final=s['arms']['pinned'],s['arms']['new']
assert final['independent_overlaps']==final['all_days_connected']==s['cases']
assert final['disconnected_days']==0 and final['maximum_s']<6
rows=[]
for p in sorted(root.glob('cases-*.csv')):
    rows.extend(csv.DictReader(p.open()))
assert len(rows)==2000 and sorted(r['file'] for r in rows)==[f'{i:04d}' for i in range(2000)]
assert all(r['new_independent'].lower()=='true' for r in rows)
delta=final['score']-base['score']
gap=s['highest_reconstructed_score']-final['score']
is_new=delta>0
first='本番首位水準を同条件で超過' if gap<0 else ('本番首位水準と同点' if gap==0 else '本番首位水準は未達')
progress='既存最良を更新' if is_new else '既存最良は維持'
wins,ties,losses=s['pairwise']['new_vs_pinned']['wtl']
abs0,abs1=base['absolute_total'],final['absolute_total']
gap_name='差' if gap>=0 else '超過'
text=f"""# AHC017 正式同条件の再現結果：{progress}、{first}
 
過去本番と同じ2,000入力を公式ジェネレータ・SHAで照合。順位相当は、**実際の提出ではなく**、当時の参加者を同じケース別最小値で再集計したところにこの実装を加えた試算。旧実装の全件は以前に凍結した証跡を使い、新実装は公式Rust採点と独立全点対Dijkstraを**全2,000出力**で突き合わせた。
 
| 実装 | 旧公式基準での相対点 | 新旧と歴史上全参加者で共通の相対点 | 相当順位 |
|---|---:|---:|---:|
| 旧実装 | {base['fixed']:,} | {base['score']:,} | {base['rank']} |
| 今回 | {final['fixed']:,} | {final['score']:,} | {final['rank']} |
 
当時の首位 bowwowforeach の公式値 **{s['official_first']:,}**、共通基準での同参加者 **{s['reconstructed_first']:,}**。共通基準の歴史上最高 **{s['highest_reconstructed_score']:,}**。今回と最高の{gap_name} **{abs(gap):,}**、旧実装からの共通点変化 {delta:+,}。ケース最小値の更新 {s['new_minima']:,}件。
 
絶対不満度は **{abs0:,} → {abs1:,}**（{(abs1/abs0-1)*100:+.3f}%、{wins:,}勝 {ties:,}分 {losses:,}敗）。全日連結、合法2,000/2,000、最大実測{final['maximum_s']:.6f}秒、中央値{final['median_s']:.6f}秒（6秒制限、同一ローカルホスト、各ケース専用CPU）。別の確認60と固定仕事測定は [VERIFICATION.md](VERIFICATION.md)、[ADDITIONAL_DIAGNOSTICS.md](ADDITIONAL_DIAGNOSTICS.md)。次の具体案は [NEXT_EXPERIMENT.md](NEXT_EXPERIMENT.md)。
 
[公式問題・採点規則](https://atcoder.jp/contests/ahc017/tasks/ahc017_a)・[本番最終順位](https://atcoder.jp/contests/ahc017/standings)・[公式数値の同一性の照合](formal/OFFICIAL_EVIDENCE.md)。他の参加者のコード・提出・解説なし。外部提出やmainマージなし。
"""
report.write_text(text);print(text)
