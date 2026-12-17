"""Analyze *observed* divergence, not the unobserved outcome of a hypothetical policy."""
from pathlib import Path
import sys,csv,re,gzip,math,statistics,json
from collections import defaultdict
src,tapes,branch,out=map(Path,sys.argv[1:])
trace=defaultdict(dict)
for r in csv.DictReader(branch.open()):trace[r['file']][r['arm']]=r
from board_history import adj, history as saved_history
def history(file,arm,m,snapshot=False):
    return saved_history(src,tapes,file,arm,m,snapshot)
if __name__=='__main__':
    rows=[]
    for name,arms in trace.items():
        m=int(arms['root']['M'])
        ref=history(name,'old44',m)
        for arm,r in arms.items():
            t=int(r['t'])
            alt=history(name,arm,m)
            assert alt[:t]==ref[:t] and alt[-1]['raw']==int(r['new_final']) and ref[-1]['raw']==int(r['old_final'])
            row={'file':name,'arm':arm,'M':m,'U':r['U'],'t':t,'stage':r['phase'],'steps_left':100-t}
            for label,d in [('next',1),('three',3),('five',5),('horizon',10),('long',25),('final',100-t)]:
                j=t+d-1
                for k in ('raw','us','top','my_islands','top_islands'):
                    row[label+'_'+k]=alt[j][k]-ref[j][k] if j<100 else ''
                row[label+'_new_leader']=int(alt[j]['leader']!=ref[j]['leader']) if j<100 else ''
            rows.append(row)
    with (out/'trajectory.csv').open('w') as f:
        w=csv.DictWriter(f,fieldnames=rows[0],lineterminator='\n')
        w.writeheader();w.writerows(rows)
    summ={}
    for arm in ('root','eps','both'):
        z=[r for r in rows if r['arm']==arm]
        table={}
        for name in ('next','three','five','horizon','long','final'):
            part=[r for r in z if r[name+'_raw']!='']
            pos=[r for r in part if r[name+'_raw']>0]
            neg=[r for r in part if r[name+'_raw']<0]
            table[name]=dict(n=len(part),ahead=len(pos),behind=len(neg),ahead_then_lose=sum(r['final_raw']<0 for r in pos),
                behind_then_win=sum(r['final_raw']>0 for r in neg),different_leader=sum(r[name+'_new_leader'] for r in part),
                median_delta=statistics.median(r[name+'_raw'] for r in part),total_delta=sum(r[name+'_raw'] for r in part))
        summ[arm]=table
    (out/'trajectory.json').write_text(json.dumps(summ,indent=2)+'\n')
    for k,t in summ.items():
     print(k,t['next'],t['horizon'],t['final'])
    
