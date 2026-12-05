import csv, hashlib, importlib.util, json, re, subprocess, tempfile
from pathlib import Path
p=Path('frozen/problems/ahc009/benchmark.py')
spec=importlib.util.spec_from_file_location('paired',p)
bench=importlib.util.module_from_spec(spec);spec.loader.exec_module(bench)
with open('grid-forward-restrict-official-actions.tsv') as f: rows=list(csv.DictReader(f,delimiter='\t'))[::3][:32]
vis=Path('tools/target/release/vis').resolve()
with tempfile.TemporaryDirectory() as d:
 for i,row in enumerate(rows):
    n=row['case']; inp=Path(f'tools/in/{n}.txt')
    src=inp.read_bytes()
    assert hashlib.sha256(src).hexdigest()==row['input_sha256']
    src=src+row['actions'].encode()+b'\n'
    for seed in (24819,527331,690087):
        found={}
        for method in ('greedy','anneal')[::1 if i%2==0 else -1]:
            cmd=['bin/turn-anneal-acceptance',method,str(seed)]
            if seed==24819:
                cmd[0]+='-check'
            r=subprocess.run(cmd,input=src,capture_output=True,check=True,timeout=3)
            trace=r.stderr.decode().split(); assert len(trace)==7
            assert int(trace[0])==600
            a=r.stdout.decode().strip()
            output=Path(d)/'out.txt';output.write_text(a+'\n')
            official=subprocess.check_output([vis,inp.resolve(),output],cwd=d,text=True)
            score=bench.score(inp,a)
            assert int(re.fullmatch(r'Score = (\d+)\s*',official)[1])==score
            found[method]={'score':score,'sha':hashlib.sha256(r.stdout).hexdigest(),
                           'attempts':int(trace[1]),'accept':int(trace[2]),'worse':int(trace[3]),
                           'crossed':int(trace[4]),'depth':float(trace[5]),'duration':int(trace[6])}
        print(json.dumps(dict(case=n,seed=seed,start=int(row['score']),**found)),flush=True)
