
from pathlib import Path
import sys,json,hashlib,datetime
p=Path(__file__).resolve().parent
presets=json.loads((p/'presets.json').read_text())
cmd=sys.argv[1]
if cmd=='sources':
  d=Path(sys.argv[2]);d.mkdir(exist_ok=True)
  for tag,(name,flags) in presets.items():
    text=(p/(name+'.cpp')).read_text()
    defs="".join(f'#define {k} {v}\n' for k,v in flags.items())
    # Production source is directly compilable with exactly these definitions.
    actual=('#pragma GCC optimize("O3")\n'+defs if flags else '')+text
    (d/(tag+'.cpp')).write_text(actual)
elif cmd=='select':
  d=Path(sys.argv[2])
  m=json.loads((p/'dev-final.json').read_text())['dev-final']
  names=[x for x in presets if x in m and x not in ('old','speed','hot','extra')]
  pth=max((m[x]['overall']['scores'][1],-m[x]['overall']['max_s'],x)
       for x in names if m[x]['overall']['n']==40 and m[x]['overall']['max_s']<1.87)
  total,negative_time,name=pth
  data=(d/(name+'.cpp')).read_bytes()
  a=hashlib.sha256(data).hexdigest()
  (p/'candidate.cpp').write_bytes(data)
  now=datetime.datetime.now(datetime.UTC)
  (p/'CANDIDATE_FREEZE.txt').write_text(f'{a}  candidate.cpp\nUTC={now.isoformat()}\narm={name}\nsource={presets[name][0]}.cpp\nflags={presets[name][1]}\nselected_dev_points={total}\nselected_dev_max_time={-negative_time}\nFrozen before first holdout, stress or authentic outcome.\n')
else:raise SystemExit(2)
