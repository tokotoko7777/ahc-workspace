#!/usr/bin/env python3
"""Immutable metadata and validation for ONLY the frozen native-live arm pair."""
from hashlib import sha256
import json
from pathlib import Path
import re

PINS = {
    'SHA256SUMS': '66f7534b964ca310744553b0de06c06de3ec7c81b8e2f12ca61721832d38937f',
    'EXACT_FREEZE.sha256': 'f63f2c83510aa7bcc71ba524925c83d17686c53ff5f14f97a1450312e10cd8a7',
    'exact-lock.log': '424d04f870e6d5feabe25dff638ad76d64aefe1b02990cfad3f8f90d9e5008a4',
    'bound-plan.json': '60f0b44996673453f8bc45222a4549549e4a0bb5e8a1d86ef96fc80b4936650e',
    'bench_morton_3d': '1a8c036ad89ceb85643d99c345337f4b2b73797dca4b278fb2f8d4fb3b25f3d7',
    'bench_morton_3d.cpp': '9ddade96edcd7d40e79f042183bb06e8e8991640612bf13d797885a73727e747',
    'BENCHMARK_PROTOCOL.md': 'cf395191712136fc71ba803cb591021ddcb6063936c0d1e3b84d378853c54fe4',
    'tapes/manifest.json': '7e7c7f6878bc163942ce049ae56213693a4838f3ec28ba3710057c45319d8199',
}
# This path is frozen jointly with the other CPU-using AHC tasks.
LOCK = Path('/workspace/shared/ahc-matched-benchmark.lock')
TIMEOUT = Path('/usr/bin/timeout')
CPU = 6
KILL_S = 2
CHILD_CAP_S = 45
PHASES = ('build', 'query')
BLOCKS = range(4)
AB = ('old-native-live','new-native-c64-live')
TYPICAL = ('q16-k15-cloud.m3t','q16-k17-corners.m3t','q16-k20-cloud.m3t')
STRESS = ('q16-k20-slim.m3t','q16-k20-hot.m3t','q16-k20-same.m3t')
TAPES = TYPICAL+STRESS
MASKS = ((False,'forward'),(True,'reverse'),(True,'forward'),(False,'reverse'))

def need(test,message):
    if not test:
        raise ValueError(message)
def sha(p):
    with p.open('rb') as f:
        h=sha256()
        for b in iter(lambda: f.read(1<<19),b''):
            h.update(b)
        return h.hexdigest()
def own_hashes():
    folder=Path(__file__).resolve().parent
    return {k:sha(folder/k) for k in ('run_native_window.py','native_common.py')}
def strict_json(path):
    def unique(pairs):
        d={}
        for k,v in pairs:
            need(k not in d,'duplicate JSON key: '+k)
            d[k]=v
        return d
    return json.loads(path.read_text(encoding='utf8'),object_pairs_hook=unique)
def file_sha_lines(path):
    result={}
    for line in path.read_text(encoding='ascii').splitlines():
        found=re.fullmatch(r'([0-9a-f]{64})  ([a-zA-Z0-9_./-]+)',line)
        need(found is not None,'SHA line malformed: '+str(path))
        digest,rel=found.groups()
        probe=Path(rel)
        need(not probe.is_absolute() and '..' not in probe.parts and rel not in result,
             'unsafe or duplicate SHA path')
        result[rel]=digest
    return result
def read_exact(stage,rows,plan):
    expected_chk=[]
    observed={}
    for name,r in rows.items():
        label=Path(name).stem
        out=stage/'exact-logs'/(label+'.stdout')
        err=stage/'exact-logs'/(label+'.stderr')
        raw=out.read_bytes()
        need(err.read_bytes()==b'','nonempty verification stderr: '+label)
        match=re.fullmatch(rb'exact\t([0-9]+)\t([0-9]+)\t([0-9]+)\t([0-9a-f]{1,16})'
                           rb'\t([0-9a-f]{1,16})\t([0-9a-f]{1,16})\n',raw)
        need(match is not None,'verify result format: '+label)
        n,q,arms,*d=match.groups()
        need((int(n),int(q),int(arms))==(r['points'],r['queries'],9 if r['tubes'] else 6),
             'verify result coverage: '+label)
        observed[name]={'stdout_sha256':sha256(raw).hexdigest(),'stderr_sha256':sha256(b'').hexdigest(),
                        'digest':dict(zip(('first','forward','reverse'),(x.decode('ascii') for x in d)))}
        expected_chk.append({'tape':name,'tape_sha':r['sha256'],
                             'command':['./bench_morton_3d','verify','tapes/'+name]})
    need(plan.get('verify_bound') is True and plan['verify']==expected_chk,'plan not bound to the verify roster')
    return observed

def choose_jobs(plan,rows,observed):
    selected=[x for x in plan['timing'] if x['pair']=='native-live']
    jobs=[]
    for phase in PHASES:
        repeats=16 if phase=='build' else 24
        for block,(swap,qdir) in enumerate(MASKS):
            arms=tuple(reversed(AB)) if swap else AB
            for tape in (reversed(TAPES) if swap else TAPES):
                r=rows[tape]
                need(r['queries']==1000 and r['tubes'] in (15,17,20),'wrong native workload')
                digest=observed[tape]['digest']['first' if phase=='build' else qdir]
                tail=[str(repeats),digest] if phase=='build' else [str(repeats),qdir,digest]
                expected={'pair':'native-live','phase':phase,'block':block,'tape':tape,
                          'tape_sha':r['sha256'],'order':list(arms),'repetitions':repeats,
                          'query_order':None if phase=='build' else qdir,
                          'commands':[['./bench_morton_3d',phase,'tapes/'+tape,arm]+tail for arm in arms]}
                idx=len(jobs)//2
                need(idx<len(selected) and selected[idx]==expected,'native plan order/recipe differs')
                for order,command in enumerate(selected[idx]['commands']):
                    jobs.append({'serial':len(jobs),'phase':phase,'block':block,'tape':tape,
                                 'arm':arms[order],'order_in_pair':order,'queries_per_pass':r['queries'],
                                 'tape_sha256':r['sha256'],'repetitions':repeats,
                                 'query_order':expected['query_order'],'command':command})
    need(len(selected)==48 and len(jobs)==96,'native plan not exactly 6×4×2×2')
    return jobs

def actual_stdout(raw,job):
    need(raw.endswith(b'\n'),'truncated benchmark stdout')
    lines=raw.splitlines()
    def validate_line(line,n):
        fields=line.split(b'\t')
        need(len(fields)==n and all(re.fullmatch(rb'[0-9]{1,20}',f) for f in fields),
             'bad benchmark stdout column')
        return tuple(int(f) for f in fields)
    if job['phase']=='build':
        need(len(lines)==job['repetitions'],'missing/extra build rows')
        a=[validate_line(line,5) for line in lines]
        need(all(i==rep and x>0 and y>0 and dw>=0 and dc>=0
                 for i,(rep,x,y,dw,dc) in enumerate(a)),'bad build row/order')
        return a
    need(job['phase']=='query' and len(lines)==1,'unexpected query rows')
    rep,nq,wall,cpu=validate_line(lines[0],4)
    need(rep==job['repetitions'] and nq==rep*job['queries_per_pass'],'query workload count differs')
    need(wall>0 and cpu>0,'invalid query clock result')
    return (rep,nq,wall,cpu)

def verify_stage(stage):
    stage=Path(stage).resolve(strict=True)
    actual={k:sha(stage/k) for k in PINS}
    need(actual==PINS,'frozen binary/plan/source provenance differs')
    top=file_sha_lines(stage/'SHA256SUMS')
    need(all(sha(stage/rel)==h for rel,h in top.items()),'source/tape manifest mismatch')
    need(file_sha_lines(stage/'EXACT_FREEZE.sha256')=={k:PINS[k] for k in ('bench_morton_3d','bound-plan.json')},
         'exact freeze missing benchmark binary or plan')
    roster=strict_json(stage/'tapes/manifest.json')
    need(roster['format']=='M3DTAPE1' and len(roster['rows'])==13,'tape manifest coverage differs')
    rows={row['tape']:row for row in roster['rows']}
    need(len(rows)==13,'duplicate tape')
    for name,r in rows.items():
        need(Path(name).name==name and top.get('tapes/'+name)==r['sha256'],'tape SHA mismatch: '+name)
    plan=strict_json(stage/'bound-plan.json')
    exact=read_exact(stage,rows,plan)
    jobs=choose_jobs(plan,rows,exact)
    return stage,actual,exact,jobs
