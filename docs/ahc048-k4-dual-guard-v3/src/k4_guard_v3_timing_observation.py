#!/usr/bin/env python3
"""Post-run description only, never used by the guard gate."""
import csv,json,statistics,sys
from datetime import datetime,timezone,timedelta
from pathlib import Path
p=Path(sys.argv[1]);out=Path(sys.argv[2])
assert len(sys.argv) in (3,5)
jst=timezone(timedelta(hours=9))
def stamp(x):return datetime.fromtimestamp(x/1e9,jst).isoformat(timespec='milliseconds')
w=[int(datetime.fromisoformat(s).timestamp()*1e9) for s in sys.argv[3:]]
def timed(row):
    stem=f"{row['case']}.{row['trial']}.{row['mode']}"
    ns=(p/'raw'/f'{stem}.out').stat().st_mtime_ns
    wall=float(row['wall_s']);cpu=float(row['cpu_s'])
    begin=ns-round(wall*1e9)
    overlap='unknown' if not w else str(int(begin<w[1] and ns>w[0]))
    return dict(case=row['case'],group=row['group'],trial=row['trial'],mode=row['mode'],
                estimated_begin=stamp(begin),out_file_mtime=stamp(ns),
                out_file_mtime_ns=ns,wall_s=wall,subprocess_cpu_s=cpu,
                wall_minus_cpu_s=wall-cpu,reported_other_run_overlaps=overlap,score=int(row['score']))
rows=[timed(r) for r in csv.DictReader((p/'scores.csv').open())]
assert len(rows)==288
with (out/'wall_timeline.csv').open('w') as f:
    q=csv.DictWriter(f,rows[0].keys());q.writeheader();q.writerows(rows)
def stats(r):
    if not len(r):return {'n':0}
    fields=('wall_s','subprocess_cpu_s','wall_minus_cpu_s')
    return dict(n=len(r),by_field={k:dict(min=min(x[k] for x in r),median=statistics.median(x[k] for x in r),max=max(x[k] for x in r)) for k in fields})
grouped={}
for phase in ('negative','fixed'):
    for g in ('all','short','edge','kshort','klong'):
        for flag in (('0','1') if w else ('unknown',)):
            q=[r for r in rows if r['trial']==phase and (g=='all' or r['group'].endswith('-'+g)) and r['reported_other_run_overlaps']==flag]
            grouped[phase+'.'+g+'.'+flag]=stats(q)
j=dict(n=len(rows),window=sys.argv[3:],
       definition='output file mtime after subprocess is an approximate end; estimated begin subtracts independently logged wall duration; not a CPU trace; no change to gate or inclusion',
       statistics=grouped)
(out/'timing_observation.json').write_text(json.dumps(j,sort_keys=True,indent=2)+'\n')
print(json.dumps(j,sort_keys=True,indent=2))
