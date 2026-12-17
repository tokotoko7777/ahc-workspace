#!/usr/bin/env python3
"""AHC048 diagnosis only. Reads a frozen tally, never actual inputs or solver."""
import argparse,csv,hashlib,json
from pathlib import Path
N=2000; MAX=10**9
SCORE=242684049785; LEADER=1129730769846; GAP=LEADER-SCORE
KNOWN_LEDGER={
 '53b417edf4d654382eb5633b69409184b74a058e2271674206f148d987539d6a', # portable Git copy
 '2b0854d99d3e261a255012e8420bb20403ada713b5438c9b4f7fc9a89423df36', # original official replay table
}
AUDIT='ea54f380f501e66e2b44a182f8afac845284bee4e8cbb438f7d644429dbf9426'
HISTORY='f02a950cc7e4a4b69d4da7579d88758d4d87ceefb62588c76501b00407177f1a'
K=(('6–9',6,9),('10–14',10,14),('15–20',15,20))
K_ACTIVE=(('7–9',7,9),('10–14',10,14),('15–20',15,20))
T=(('≤6,000',0,6000),('6,001–13,999',6001,13999),('14,000–23,999',14000,23999),('≥24,000',24000,64000))
D=(('10–99',10,99),('100–999',100,999),('1,000–10,000',1000,10000))
FIELDS=['family','K','T','D','n','candidate','champion','gap_champion_minus_candidate',
        'headroom_to_recorded_min','gap_full_after_independent_group_headroom','win','tie','loss']
def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def load(p):
    with p.open() as f:
        z=[]
        for r in csv.DictReader(f):
            z.append(tuple(int(r[k]) for k in ('K','T','D','new_relative','original_champion_common')))
    return z
def select(z,klo=2,khi=20,tlo=0,thi=64000,dlo=10,dhi=10000):
    return [r for r in z if klo<=r[0]<=khi and tlo<=r[1]<=thi and dlo<=r[2]<=dhi]
def cut(family,kl,tl,dl,z):
    a=sum(r[3] for r in z);b=sum(r[4] for r in z)
    n=len(z);cap=n*MAX-a
    return dict(zip(FIELDS,(family,kl,tl,dl,n,a,b,b-a,cap,GAP-cap,
        sum(r[3]>r[4] for r in z),sum(r[3]==r[4] for r in z),sum(r[3]<r[4] for r in z)),strict=True))
def save(out,groups,srcsha):
    assert not out.exists();out.mkdir(parents=True)
    with (out/'groups.csv').open('x',newline='') as f:
        w=csv.DictWriter(f,FIELDS,lineterminator='\n');w.writeheader();w.writerows(groups)
    doc=dict(ledger_sha256=srcsha,formal_audit_sha256=AUDIT,historical_aggregate_sha256=HISTORY,
             cases=N,champion='montplusa',candidate=SCORE,champion_common=LEADER,full_gap=GAP,
             per_case_max_at_recorded_min=MAX,strict_rank_not_inferred_from_groups=True,
             output_contains_aggregates_only=True, groups=groups)
    (out/'summary.json').write_text(json.dumps(doc,ensure_ascii=False,indent=2)+'\n')
    p=[]
    def table(title,family,k=False,t=False,d=False):
        p.extend(['## '+title,''])
        fields=(['K'] if k else [])+(['T'] if t else [])+(['D'] if d else [])
        names=fields+['件数','106位版','首位','残り差','固定min上限','差/件','勝/分/敗']
        p.extend(['| '+' | '.join(names)+' |','| '+' | '.join(['---']*len(names))+' |'])
        for r in groups:
            if r['family']!=family:continue
            n=r['n'];g=r['gap_champion_minus_candidate']
            fmt=lambda x:f'{x/MAX:,.3f}'
            out=[r[x] for x in fields]+[str(n),fmt(r['candidate']),fmt(r['champion']),f'{g/MAX:+,.3f}',
                fmt(r['headroom_to_recorded_min']),f'{g/(MAX*n):+,.3f}' if n else '空',f"{r['win']}/{r['tie']}/{r['loss']}"]
            p.append('| '+' | '.join(out)+' |')
        p.append('')
    p.extend(['# AHC048 106位版の相対点残差（集計のみ）','',
        '点数・差/件の単位は十億点。残り差 = 首位 − 106位版（負は106位版が上回る）。',
        '固定min上限 = この層の全ケースで106位版が現在の共通最小値と同点を取った仮想増分。',
        '固定min上での上限であり、達成予想、独立実験、順位更新ではない。勝敗は106位版から見た首位とのケース別。',''])
    table('指定K帯 × T帯','KxT',k=True,t=True)
    table('K=6を除いた各T帯','K7+xT',t=True)
    table('K≥7のD三帯','K7+xD',d=True)
    table('K≥7の各T × D帯','K7+xTxD',t=True,d=True)
    (out/'TABLES.md').write_text('\n'.join(p)+'\n')
def main():
    p=argparse.ArgumentParser();p.add_argument('formal_results',type=Path);p.add_argument('output',type=Path);a=p.parse_args()
    d=a.formal_results
    led=d/'audit-cases.csv';v=sha(led);assert v in KNOWN_LEDGER
    assert sha(d/'audit.json')==AUDIT and sha(d/'history-recalc.csv')==HISTORY
    audit=json.loads((d/'audit.json').read_text())
    assert audit['new_rank_equivalent']==106 and audit['formal_valid']==N and audit['minima_changed']==0
    assert audit['common_leader']==['montplusa',LEADER] and audit['new_relative_on_common_min']==SCORE
    with (d/'history-recalc.csv').open() as f:
        rr=list(csv.DictReader(f));assert len(rr)==1205 and rr[0]==dict(name='montplusa',original=str(LEADER),common=str(LEADER),rank='1')
        assert max(int(r['common']) for r in rr)==LEADER
    z=load(led);assert len(z)==N and all(0<=r[j]<=MAX for r in z for j in (3,4))
    assert sum(r[3] for r in z)==SCORE and sum(r[4] for r in z)==LEADER
    gs=[cut('totals','全','全','全',z)]
    for name,l,u in (('2–5',2,5),('6',6,6),('6以上',6,20),('7以上',7,20),*K_ACTIVE):
        gs.append(cut('totals',name,'全','全',select(z,l,u)))
    gs.append(cut('totals','7以上','≥14,000','全',select(z,7,20,14000)))
    for name,l,u in K:
        for t,mi,mx in T:gs.append(cut('KxT',name,t,'全',select(z,l,u,mi,mx)))
    for name,l,u in (K_ACTIVE[0],('6',6,6)):
        for t,mi,mx in T:gs.append(cut('separateK6',name,t,'全',select(z,l,u,mi,mx)))
    for t,mi,mx in T:
        gs.append(cut('K7+xT','7以上',t,'全',select(z,7,20,mi,mx)))
        for db,di,dx in D:gs.append(cut('K7+xTxD','7以上',t,db,select(z,7,20,mi,mx,di,dx)))
    for db,di,dx in D:
        gs.append(cut('K7+xD','7以上','全',db,select(z,7,20,dlo=di,dhi=dx)))
        for name,l,u in K_ACTIVE:
            gs.append(cut('K7+xD-by-K',name,'全',db,select(z,l,u,dlo=di,dhi=dx)))
            for t,mi,mx in T:gs.append(cut('K7+xTxD-by-K',name,t,db,select(z,l,u,mi,mx,di,dx)))
    def check(family,target):
        g=[r for r in gs if r['family']==family]
        for k in ('n','candidate','champion','gap_champion_minus_candidate','headroom_to_recorded_min','win','tie','loss'):
            assert sum(r[k] for r in g)==target[k]
    check('KxT',gs[3])
    for f in ('K7+xT','K7+xD','K7+xTxD','K7+xTxD-by-K','K7+xD-by-K'):check(f,gs[4])
    save(a.output,gs,v)
    print('diagnostic rows',len(gs),'; formal case-level data not emitted')
if __name__=='__main__':main()
