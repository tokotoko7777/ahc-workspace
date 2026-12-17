#!/usr/bin/env python3
"""Result README after genuine-case replay, only from verified logs."""
from pathlib import Path
import json,csv,sys
x=Path(sys.argv[1]);root=x/'results'
a=json.loads((root/'audit.json').read_text());r=json.loads((root/'readback.json').read_text());p=json.loads((root/'solo.json').read_text())
assert r['candidate_joint']==a['candidate_on_joint'] and r['old111_joint']==a['old111_on_joint'] and r['archived_judges_checked']==2000
g=a['groups']
rank0=a['old111_rank_on_joint'];rank1=a['candidate_rank_equivalent']
groups=[]
for k,label in [('all','全体'),('K5eligible','K5適用'),('off','K5非適用の全体'),('offK5','K5だがT不足'),('K4Dual','K4既存二レーン条件'),('K4Other','K4その他'),('KOther','K4/K5以外'),('shortT','T≤6,000'),('K5eligibleLowD','K5適用/D<100'),('K5eligibleMidD','K5適用/100≤D<1,000'),('K5eligibleHighD','K5適用/D≥1,000')]:
    b=g[k];w,t,l=b['absolute_wtl'];groups.append(
 f"|{label}|{b['n']}|{b['valid']}|{b['old_abs']:,}|{b['new_abs']:,}|{w}/{t}/{l}|{b['delta']:+,}|{b['q19_new']}/{b['q38_new']}|")
leader,score=a['leader_on_joint']
by=lambda nm:list(csv.DictReader((root/nm).open()))
w=by('worst-relative.csv')[0];co=by('worst-absolute.csv')[0]
fmt=lambda fn:(root/fn).read_text().strip().split('T')[-1] if (root/fn).exists() else 'ログ記録なし'
print(f'''# AHC048 K5二レーン拡張: 本番同条件2,000
 
凍結した[現111位相当](../ahc048-k4-dual-formal/)と、K5/T≥14,005だけに新しい枝を追加したS。広い独立ゲートで適用48/48両対照に勝利、対象外48の固定・同一時計・実時間ガードも通過した後の比較。AtCoderへ未提出、mainは未変更。順位は公開数値1,205行を同じcase-minで見た**相当値**。
 
|指標|旧111の台帳|新S|
|---|---:|---:|
|共通相対（大きいほど良い）|{a['old111_on_joint']:,}|**{a['candidate_on_joint']:,}**|
|順位相当|{rank0}|**{rank1}**|
|絶対費用（小さいほど良い、全合法の合計）|{g['all']['old_abs']:,}|{g['all']['new_abs']:,}|
 
相対差 **{a['gain_joint']:+,}**。元公開首位montplusa **{a['original_winner_rel']:,}**、新旧共通基準での首位 {leader} **{score:,}**、Sとの差 **{a['delta_to_leader']:,}**。ケース最小値変更{a['mins_updated']}件。0/無効は相対0、最小値から除く。全参加者を同じ基準・整数半上げ2式で再計算し、独立のdivmod検算は2,000/1,205行と全入出力・公式stdoutのSHAを確認した。[公式ルール](https://atcoder.jp/contests/ahc048/tasks/ahc048_a)、[公開ケース](https://img.atcoder.jp/ahc_standings/ahc048/input.csv)、[公開絶対点](https://img.atcoder.jp/ahc_standings/ahc048/result.csv)、[公式順位結果](https://atcoder.jp/contests/ahc048/results/json)。
 
|層|件数|有効|旧絶対|S絶対|絶対勝/分/敗|共通相対差|新q19/q38採用|
|---|---:|---:|---:|---:|---:|---:|---:|
{chr(10).join(groups)}
 
相対側の最大悪化{w['file']}（K{w['K']} / T{w['T']}、差{int(w['delta_relative']):+,}）、絶対側の最大悪化{co['file']}（K{co['K']} / T{co['T']}、費用{int(co['old111']):,}→{int(co['new_valid_cost']):,}）。適用しないケースに記録されたlive揺れは置き換えず、個別に分ける。[全明細](results/audit-cases.csv)、[悪化相対](results/worst-relative.csv)、[悪化絶対](results/worst-absolute.csv)。K5適用は{g['K5eligible']['both_q_ready']}件で両候補を完了。
 
公式Rust＋独立BFS/bitsetで{a['valid']:,}/2,000合法。[新規solo9](results/solo.json)は既存seedから派生しない独立u64、9/9合法、壁最大 **{p['maxwall']:.9f}s**、CPU最大{p['maxcpu']:.6f}s。7worker（CPU0–6）による全件の最大壁 **{g['all']['maxwall']:.9f}s** は並行測定なので別扱い。ソルバーの起動〜stdout受取で、採点器は別。実験開始{fmt('batch-start.txt')}、終了{fmt('batch-end.txt')}（JST）。AtCoder環境の壁時計と混同しない。
 
[集計](results/audit.json)、[独立読戻し](results/readback.json)、[元の事前計画](protocol/REGISTERED_README.md)、[広い独立ゲート](../ahc048-k5-widegate/)、[再現](REPRODUCE.md)。生ログは別tar＋各SHA。必要な場合だけ ^delivery/submit.cpp^（既定のモード文字列を ^k5-portfolio^ に変えただけ、直接C++23でビルド・引数なし）。正式は未変更の ^src/k5_live_pilot.cpp^ を明示引数 ^k5-portfolio 0^ で使用した。
'''.replace('^',chr(96)))
