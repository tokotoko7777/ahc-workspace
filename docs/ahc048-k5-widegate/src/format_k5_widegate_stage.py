#!/usr/bin/env python3
"""Generate a wide-gate stage README from completed logs, never invent a pass."""
import json,math,sys
from pathlib import Path
base,readback=map(Path,sys.argv[1:])
s=json.loads((base/'summary.json').read_text());v=json.loads(readback.read_text())
assert s['wide_gate_pass']==v['wide_gate_pass']
p,n=s['positive'],s['negative']
lookup={'natural-long':'通常K5/T≥14,005','boundary':'T=14,005','high-d':'D=10,000','all':'適用計'}
lines=[]
for k in lookup:
    g=p['eligible'][k];a,b=g['A'],g['B']
    fs=lambda x: f'{x:,}'
    ratio=(1-a['new']/a['old'])*100 if a['old'] else float('nan')
    lines.append(f"|{lookup[k]}|{a['n']}|{fs(a['old'])}|{fs(b['old'])}|{fs(a['new'])}|{ratio:.2f}%|"
                 f"{a['wins']}/{a['ties']}/{a['losses']}・{b['wins']}/{b['ties']}/{b['losses']}|"
                 f"{fs(a['max_excluded'])} / {fs(b['max_excluded'])}|")
stat=lambda key:(100*math.expm1(n[key]['upper95'])) if key in n else float('nan')
tail=100*math.expm1(n['logtail']) if 'logtail' in n else float('nan')
state='通過' if s['wide_gate_pass'] else '不通過'
a_changed=v['old_A_changes'];d_changed=v['new_D_changes']
readme=f'''# AHC048 K5二レーン・追加の広い独立確認: {state}

[現111位相当](../ahc048-k4-dual-formal/)の変えない旧との比較。適用48、対象外48を事前に選び、公式本番2,000は使っていない。凍結Dの時刻予算・配合・対象判定は[小段](../ahc048-k5-small-independent/)からそのまま。配合指紋と点/操作を照合し、先の小段の旧A側に揺れ1件あった事実も保持する。対象外では固定と時計で確認した同値と、別のlive変動を同じものと扱わない。

|適用層|件数|A旧絶対費用|B計算影|D|A比改善|A比・B比 勝分敗|最大1件除外改善 A/B|
|---|---:|---:|---:|---:|---:|---|---:|
{chr(10).join(lines)}

適用ライブ合法数{p['valid']}/144、最大solo壁{p['maxwall']:.9f}秒。q19単独（固定描画、同時間C腕ではない）費用合計{p['only_q19_official']:,}、q38合計{p['only_q38_official']:,}。D採用q19/q38={p['q19_selected']}/{p['q38_selected']}。B/Dの候補計算一致と全完了状態={p['matching']}。公式Rust＋独立bitset/BFS。時間上限2.60秒。

対象外 live192、固定96、clock12。固定同値={n['fixed']}、同一時計={n['clock']}。対応A1/A2で費用が変わった例は{len(a_changed)}/48、D1/D2は{len(d_changed)}/48。対象外の最大solo壁{n['maxwall']:.9f}秒。層等重みのlive非劣性は平均U95 {stat('logmean'):+.6f}%（閾値 +0.20%）、幅差U95 {stat('logwidth'):+.6f}%（+0.20%）、tail最大 {tail:+.6f}%（+2.00%）。対応ごとの生値はCSVに保存。K4の旧計算は正常な適用を許し、「K5新計算0」のみ禁止条件。
 
[事前計画](protocol/K5_WIDEGATE_PROTOCOL.md)、[判定](results/summary.json)、[独立読戻し](results/readback.json)、[適用比較](results/positive_compare.csv)、[対象外比較](results/off_diffs.csv)。CPU6の共有排他で実測。生出力は別tar（SHA同梱）。開始前の計画・全200生成/96採用・旧除外8,048のハッシュを公開してから採点した。後出しのケース除外なし。正式は既存111のまま。この独立結果を親が確認して別途開始指示が出るまでは、[正式候補の事前登録](../ahc048-k5-formal-preregistration/)は実行待ち。
'''
print(readme,end='')
