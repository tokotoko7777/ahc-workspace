#!/usr/bin/env python3
"""Render the final generated-case decision (never computes or opens history)."""
import csv,json,sys
from pathlib import Path
g=Path(sys.argv[1]);results=Path(sys.argv[2]);dst=Path(sys.argv[3])
x=json.loads(g.read_text())
profiles=json.loads((results/'frozen-cohort-stats.json').read_text())
def fmt(s):return format(s,',')
def ratio(x,y):return f'{100*(x-y)/y:+.3f}%'
best='正式2,000件の既存最良 **1,852,697,050,188点・14位相当**。公式首位 bowwowforeach **1,993,227,663,417点**、差 **140,530,613,229点**。'
intro=best
if x['passed']:
 intro+=' 保留を通過したため真正本番の二重採点が別途必要。集計完了までは歴史得点を更新しない。'
else:
 intro+=' 今回の候補は正式追試の事前ゲートを通らず、本番には走らせていない。最良版は更新なし。'
lines=['# AHC017: 同じ最短路を塞ぐ工事のまとめ直し', '',intro,'',
       '## 未使用の公式ジェネレータ入力（小さいほどよい）','',
       '|コホート|旧3700ms|旧4450ms|別初期解3700ms|同じ提案法の≤2辺|凍結3根集約|対最強対照|勝/同/敗|',
       '|---|---:|---:|---:|---:|---:|---:|---:|']
for tag,label,ref in [('held','未使用36','held_control'),('stress','容量ストレス24','stress_control')]:
 r=x[tag];k=r[x[ref]]
 vals=[fmt(r[d]['control']) for d in ('old','strong','restart','narrow')]
 w=f'{k["wins"]}/{k["ties"]}/{k["losses"]}'
 lines.append('|'+label+'|'+'|'.join(vals)+f'|{fmt(k["candidate"])}|{ratio(k["candidate"],k["control"])}|{w}|')
h=x['held'][x['held_control']];z=x['stress'][x['stress_control']]
lines+=['',f'最大1件の改善を除いた差: 未使用 {h["drop_largest"]:+,}、ストレス {z["drop_largest"]:+,}。同時間の狭い版に対し未使用は {ratio(x["held"]["narrow"]["candidate"],x["held"]["narrow"]["control"])}。',
          f'候補の最大実行時間: 未使用 {h["max_wall"]:.4f} 秒、ストレス {z["max_wall"]:.4f} 秒。全300組で公式・独立整数値が一致し、切断0。図の頂点×日数が大きい生成4件で候補の最大RSSは15,464 KiB（全件のメモリ上限ではない）。',
          '', '### 工事日数別（選んだ最強対照との差）','',
          '|コホート|日数|ケース|対照|候補|差率|勝/同/敗|','|---|---|---:|---:|---:|---:|---:|']
for tag,lab,re in [('frozen-holdout','未使用',x['held_control']),('frozen-stress','ストレス',x['stress_control'])]:
 data=profiles[tag]['cohorts']
 for band in ('D5-13','D14-22','D23-30'):
  old=data[band][re];new=data[band]['candidate']
  # paired W/T/L against the strongest selected aggregate control.
  rows=list(csv.DictReader((results/(tag+'.csv')).open()))
  a={r['file']:(int(r['D']),int(r['score'])) for r in rows if r['arm']==re}
  b={r['file']:int(r['score']) for r in rows if r['arm']=='candidate'}
  key={'D5-13':(5,13),'D14-22':(14,22),'D23-30':(23,30)}[band]
  ds=[b[k]-val for k,(d,val) in a.items() if key[0]<=d<=key[1]]
  assert len(ds)==new['n'];w=f'{sum(t<0 for t in ds)}/{ds.count(0)}/{sum(t>0 for t in ds)}'
  lines.append(f'|{lab}|{band}|{new["n"]}|{fmt(old["raw"])}|{fmt(new["raw"])}|{ratio(new["raw"],old["raw"])}|{w}|')
lines+=['','形式ゲートの各項（True=通過）: '+', '.join(f'{k}={v}' for k,v in x['rules'].items())+'。',
        '', '## 成果と再現',
        '- 旧の凍結版は frozen14.cpp。今回3根集約の凍結研究版は frozen_basket3.cpp。より広い実験・失敗・固定仕事の速度は DEVELOPMENT.md。',
        '- 以前の正式条件と出典は OFFICIAL_EVIDENCE.md、再現は REPRODUCE.md、保留の事前議事は CONFIRMATION_PROTOCOL.md。',
        '- 予定変更を伴わない次の仮説は NEXT_EXPERIMENT.md。生成コホートのCSV明細・バイナリとケースSHAは results/・benchmarks/・manifests/。',
        '- 公式問題・採点器・生成器と公式数値、自作資料だけを利用。外部提出も行っていない。','']
dst.write_text('\n'.join(lines))
