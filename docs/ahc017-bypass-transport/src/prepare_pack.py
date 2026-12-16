#!/usr/bin/env python3
"""Build a checked compact package and an optional separate raw package."""
import argparse,csv,hashlib,json,shutil
from pathlib import Path
root=Path(__file__).resolve().parent.parent
p=argparse.ArgumentParser();p.add_argument('out',type=Path);p.add_argument('--raw',type=Path);p.add_argument('--partial',action='store_true');a=p.parse_args()
import subprocess,sys
subprocess.run([sys.executable,root/'src'/'summarize_all.py'],check=True)
out=a.out.resolve();out.mkdir(parents=True,exist_ok=True)
spec=json.loads((root/'results'/'master-summary.json').read_text())
assert a.partial or len(spec)==8
sha=lambda x:hashlib.sha256(x.read_bytes()).hexdigest()
def copy_at(source,target):
    target.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(source,target)
def _rootcopy(src):
    copy_at(src,out/src.relative_to(root))
for f in [*sorted((root/'src').iterdir()),root/'REPRODUCE.md',root/'CURRENT.md',root/'run_development.sh']:
    if f.is_file():_rootcopy(f)
for f in sorted((root/'results').rglob('*')):
    if f.is_file() and f.suffix!='.out':_rootcopy(f)
for cohort in spec:
    rawwork=root/'run'/cohort
    inp=rawwork/'manifest.json'
    copy_at(inp,out/'manifests'/f'{cohort}.json')
    copy_at(rawwork/(cohort+'.shards')/'plan.json',out/'manifests'/f'{cohort}.bind.json')
    rows=json.loads(inp.read_text())
    if not a.raw:continue
    rp=a.raw.resolve()
    s=out/'results'/(cohort+'.csv')
    for r in rows:
        f=rawwork/'in'/(r['file']+'.txt');assert sha(f)==r['input_sha']
        copy_at(f,rp/'run'/cohort/'in'/f.name)
    for r in csv.DictReader(s.open()):
        f=rawwork/(r['file']+'.'+r['arm']+'.'+cohort+'.out')
        assert sha(f)==r['out_sha']
        copy_at(f,rp/'run'/cohort/f.name)
    for f in (rawwork/(cohort+'.shards')).glob('*.json'):
        copy_at(f,rp/'run'/cohort/(cohort+'.shards')/f.name)
    copy_at(rawwork/(cohort+'.wall.json'), rp/'run'/cohort/(cohort+'.wall.json'))
    copy_at(inp,rp/'run'/cohort/'manifest.json')
    copy_at(s,rp/'results'/s.name)
if a.raw and (root/'results'/'calendar-cover.csv').exists():
    for r in csv.DictReader((root/'results'/'calendar-cover.csv').open()):
        f=root/'results'/'calendar_cover'/(r['file']+'.out')
        assert sha(f)==r['out_sha']
        copy_at(f,a.raw.resolve()/'results'/'calendar_cover'/f.name)
    copy_at(root/'results'/'calendar-cover.csv',a.raw.resolve()/'results'/'calendar-cover.csv')
lines=['# 同条件の全点対採点','',
       '小さいほうが良い。W/T/Lは対照との組。最良改善1件を除いた差は負のとき良い。CPUは全ケース合計、最大秒は壁。全件公式・独立一致で切断なし。','']
for t,k in spec.items():
    lines+=['## '+t+' / '+k['baseline']+' 対照',
        '', '|腕|全点不満度合計|W/T/L|最大改善を除いた差|幾何平均差|CPU秒|最大壁秒|',
        '|---|---:|---:|---:|---:|---:|---:|']
    for arm,x in k['bands']['all'].items():
        formatted=[arm,f"{x['score']:,}",'/'.join(map(str,x['W-T-L'])), f"{x['without_best']:+,}",
            f"{100*(x['geo_ratio']-1):+.3f}%", f"{x['cpu']:.4f}",f"{x['max_wall']:.6f}"]
        lines+=['|'+'|'.join(formatted)+'|']
    lines+=['','D帯、容量層、悪化例、出力一致、提案件数: results/master-summary.json。','']
(out/'RESULT_TABLE.md').write_text('\n'.join(lines)+'\n')
for f in [a.raw.resolve() if a.raw else None,out]:
    if f is None:continue
    files=[x for x in sorted(f.rglob('*')) if x.is_file() and x.name!='FILES.sha256']
    (f/'FILES.sha256').write_text(''.join(f'{sha(x)}  {x.relative_to(f)}\n' for x in files))
    print(f, 'files',len(files)+1,'bytes',sum(x.stat().st_size for x in files),
          'max',max((x.stat().st_size,x.relative_to(f)) for x in files))
