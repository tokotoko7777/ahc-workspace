#!/usr/bin/env python3
import csv,hashlib,json,shutil,subprocess,sys
from pathlib import Path
root=Path(__file__).resolve().parent
out=root/'checkpoints'/'ahc023-phase-turnstile'; raw=root/'checkpoints'/'ahc023-phase-turnstile-raw'
subprocess.run([sys.executable,root/'src'/'summarize_turn.py'],check=True)
s=json.loads((root/'results'/'master.json').read_text())
assert [(x['inputs'],x['outputs']) for x in s.values()]==[(16,112),(24,192),(24,192)]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
def cp(x,d):
 p=d/x.relative_to(root);p.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(x,p)
for name in ('PLAN.md','PROOF.md','BRANCH.md','CURRENT.md','REPRODUCE.md','LIBRARY_FEEDBACK.md','NEXT_EXPERIMENT.md','run_dev2.sh','run_dev3.sh','package_turn.py'):
 cp(root/name,out)
for kind in ('src','proposal','results'):
 for x in sorted((root/kind).rglob('*')):
  if x.is_file() and x.stat().st_size and '__pycache__' not in x.parts:cp(x,out)
for c in ('trace','dev1','dev2','dev3'):
 f=root/'dev'/c/'manifest.json';cp(f,out);cp(f,raw)
 for q in json.loads(f.read_text()):
  f2=root/'dev'/c/'in'/(q['file']+'.txt')
  assert sha(f2)==q['input_sha'];cp(f2,raw)
for t in ('trace-parent','trace-turn','external-shift-strict','external-shift-other',*s):
 f=root/'results'/(t+'.csv')
 if not f.is_file():continue
 cp(f,raw)
 for q in csv.DictReader(f.open()):
  i=q['file'];arm=q['arm']
  if t=='trace-parent':x=root/'dev'/'trace'/'parents'/f'{i}.{arm}.{q["rep"]}.out'
  elif t=='trace-turn':x=root/'dev'/'trace'/'probe'/f'{i}.{q["parent"]}.{arm}.out'
  elif t.startswith('external-shift'):
   name='shift-other' if t.endswith('other') else 'shift'
   x=root/'dev'/'trace'/name/f'{i}.{arm}.out'
   if not x.exists():x=root/'dev'/'trace'/'parents'/f'{i}.{arm}.0.out'
  else:x=root/'dev'/t/'out'/f'{i}.{arm}.{q["rep"]}.out'
  assert sha(x)==q['output_sha'],(t,x)
  cp(x,raw)
text=['# 新規開発の判定表','','強い遅延再構築版を主な同時間対照。大きい方が良い。すべての計測出力は公式・独立とも一致。']
for name,sec in s.items():
 text+=['',f'## {name} {sec["inputs"]}ケース','',
        '|腕|合計|強対照との差|W/T/L|最大改善を除いた差|最大壁秒|','|---|---:|---:|---:|---:|---:|']
 for k,v in sec['arms'].items():
  text.append(f"|{k}|{v['score']:,}|{v['delta']:+,}|{'/'.join(map(str,v['WTL']))}|{v['drop_max']:+,}|{v['max_wall']:.6f}|")
text+=['','ケース明細・水路層・悪化最大・全対照の組は results/master.json と各CSV。真正と以前の保留は参照していない。','']
(out/'RESULT_TABLE.md').write_text('\n'.join(text))
for d in (out,raw):
 files=[x for x in sorted(d.rglob('*')) if x.is_file() and x.name!='FILES.sha256']
 (d/'FILES.sha256').write_text(''.join(f'{sha(x)}  {x.relative_to(d)}\n' for x in files))
 print(d,len(files)+1,'max',max((x.stat().st_size,x.relative_to(d)) for x in files))
