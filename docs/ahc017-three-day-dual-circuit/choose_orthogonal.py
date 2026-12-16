"""Only development tables are inputs; no held-out or authentic values are read."""
from pathlib import Path
import csv,hashlib,json,subprocess,sys
pub=Path(sys.argv[1]);out=Path(sys.argv[2])
controls=('old','cache')
arms={
    'dual':('dev-orthogonal','dual-only.cpp'),
    'portfolio':('dev-orthogonal','dual-portfolio.cpp'),
    'only3':('dev-ablations','A-only-three.cpp'),
    'circuit':('dev-ablations','circuit.cpp'),
    'ghost':('dev-roots','ghost-only.cpp'),
    'stratified':('dev-roots','ghost-stratified.cpp'),
}
if (pub/'dev-composition.csv').is_file():
    arms['composed']=('dev-composition','B-confirm.cpp')
elif Path('run/check_composition.sh').is_file():
    subprocess.run(['bash','run/check_composition.sh'],check=True)
    arms['composed']=('dev-composition','B-confirm.cpp')
records={}
elig=[]
for k,(label,source) in arms.items():
    data={}
    for v in csv.DictReader((pub/(label+'.csv')).open()):data.setdefault((v['file'],v['rep']),{})[v['arm']]=v
    assert len(data)==12
    comparisons={}
    summed=sum(int(r[k]['score']) for r in data.values())
    legal=all(r[k]['disconnected']=='0' and float(r[k]['wall'])<=5.2 for r in data.values())
    passed=legal
    by_case={}
    for ref in controls:
        original=sum(int(r[ref]['score']) for r in data.values())
        delta=[int(r[ref]['score'])-int(r[k]['score']) for r in data.values()]
        votes=sum(x>0 for x in delta)
        gain=sum(delta)
        stable=gain-max(0,max(delta))
        comparisons[ref]=dict(ok=legal,base=original,improvement=gain,improvement_pct=100*gain/original,stable=stable,
           wtl=[votes,delta.count(0),len(delta)-votes-delta.count(0)])
        passed &= (gain*400>=original and stable>0 and votes>=6)
    records[k]=dict(source=source,sha256=hashlib.sha256((pub/source).read_bytes()).hexdigest(),absolute=summed,qualified=passed,comparisons=comparisons)
    if passed:elig.append((summed,source,k))
picked=min(elig)[2] if elig else None
out.write_text(json.dumps(dict(orthogonal_candidate=picked,blind_candidate='B0',order=[x for x in (picked,'B0') if x],
    score_origin='12 previously used development cases, no held-out outcomes',proposals=records),indent=2)+'\n')
print(picked or 'none')
