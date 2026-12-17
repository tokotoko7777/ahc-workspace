from pathlib import Path
import csv,hashlib,subprocess,sys,tempfile
index,gen,out=map(Path,sys.argv[1:]);gen=gen.resolve()
rows=list(csv.DictReader(index.open()));assert len(rows)==18
(out/'in').mkdir(parents=True,exist_ok=False);(out/'public').mkdir()
(out/'cases.csv').write_bytes(index.read_bytes())
for z in rows:
    with tempfile.TemporaryDirectory(dir=out) as q:
        t=Path(q)
        (t/'seeds').write_text(z['seed']+'\n')
        opts=[] if z['stratum']=='natural' else ['--N',z['N'],'--M',z['M'],'--eps',z['eps']]
        subprocess.run([gen,t/'seeds','-d',t/'in',*opts],capture_output=True,check=True)
        raw=(t/'in/0000.txt').read_bytes()
    assert hashlib.sha256(raw).hexdigest()==z['input_sha256']
    data=b''.join(raw.splitlines(keepends=True)[:int(z['M'])+1])
    assert hashlib.sha256(data).hexdigest()==z['public_sha256']
    (out/'in'/f"{z['file']}.txt").write_bytes(raw)
    (out/'public'/f"{z['file']}.txt").write_bytes(data)
print(len(rows),'exact generated inputs and public intros')
