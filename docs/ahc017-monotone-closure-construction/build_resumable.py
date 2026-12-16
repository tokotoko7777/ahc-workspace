#!/usr/bin/env python3
"""Create a strict per-case resumable runner without changing the measurement order."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'bench_split.py').read_text()
def put(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
put('''data_path=a.work/(a.csv.stem+'.wall.json')''','''data_path=a.work/(a.csv.stem+'.wall.json')
shards=a.work/(a.csv.stem+'.shards')
shards.mkdir(exist_ok=True)
def durable_json(path,obj):
    temp=path.with_suffix('.tmp')
    with temp.open('w') as out:
        json.dump(obj,out,sort_keys=True);out.write('\\n');out.flush();os.fsync(out.fileno())
    os.replace(temp,path)''')
put('''binder={k:hash(p.read_bytes()) for k,p in arms}''','''binder={k:hash(p.read_bytes()) for k,p in arms}
plan=dict(binaries=binder,cases={r['file']:r['input_sha'] for r in rows},
          official=hash(a.vis.read_bytes()),independent=hash(a.independent.read_bytes()))
stamp=shards/'plan.json'
if stamp.exists():assert json.loads(stamp.read_text())==plan
else:durable_json(stamp,plan)''')
put('''        for name,prog in order:
            t=time.monotonic();''','''        for name,prog in order:
            chosen=shards/(row['file']+'.'+name+'.json')
            target=a.work/(f'{row["file"]}.{name}.{a.csv.stem}.out')
            if chosen.exists():
                saved=json.loads(chosen.read_text())
                assert saved['input_sha']==row['input_sha'] and saved['arm']==name
                assert saved['out_sha']==hash(target.read_bytes())
                results.append(saved);continue
            t=time.monotonic();''')
put('''            results.append(row|dict(arm=name,rep=0,out_sha=h,wall=round(delta,8),cpu=round(c.ru_stime+c.ru_utime-b.ru_stime-b.ru_utime,8),
                metrics=z.stderr.decode().strip()))''','''            saved=row|dict(arm=name,rep=0,out_sha=h,wall=round(delta,8),cpu=round(c.ru_stime+c.ru_utime-b.ru_stime-b.ru_utime,8),
                metrics=z.stderr.decode().strip())
            durable_json(chosen,saved)
            results.append(saved)''')
put('''    data_path.write_text(json.dumps(dict(binaries=binder,rows=results),indent=2)+'\\n')''','''    durable_json(data_path,dict(binaries=binder,rows=results))''')
put('''                if h not in cache:
                    pre=['taskset','-c',str(core)]''','''                done=shards/(f+'.'+h+'.score.json')
                if h not in cache and done.exists():
                    val=json.loads(done.read_text())
                    assert val['input_sha']==r['input_sha'] and val['out_sha']==h and not val['bad']
                    cache[h]=val['score'],val['bad']
                if h not in cache:
                    pre=['taskset','-c',str(core)]''')
put('''                    cache[h]=score,bad''','''                    cache[h]=score,bad
                    durable_json(done,dict(input_sha=r['input_sha'],out_sha=h,score=score,bad=bad))''')
(p/'bench_resume.py').write_text(s)
