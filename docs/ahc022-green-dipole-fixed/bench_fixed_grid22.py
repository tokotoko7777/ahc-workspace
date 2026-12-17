import csv, hashlib, importlib.util, os
from pathlib import Path
R=Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location('audit',R/'publication/bench.py')
m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
root=R/'layout-diagnostic'
modes=['incumbent','uniform','green']
out=root/'raw-fixed';out.mkdir()
tools=R/'official/tools';exe=root/'fixed-grid'
with (root/'fixed-result.csv').open('x') as f:
 w=None
 for i,c in enumerate(csv.DictReader((root/'manifest.csv').open())):
  fn=c['file']+'.txt'
  raw=(root/'in'/fn).read_bytes()
  assert hashlib.sha256(raw).hexdigest()==c['input_sha256']
  for arm in (modes[i%3:]+modes[:i%3]):
   fixture=root/'fixed-fixtures'/arm/fn
   os.environ['AHC022_FIXED_GRID_REPLAY_PATH']=str(fixture)
   result,values,trace,elapsed=m.official(tools,exe,raw)
   assert values['placement']==int(fixture.read_text().split()[4])
   (out/f"{c['file']}.{arm}.txt").write_bytes(result)
   r=dict(c,arm=arm,elapsed=elapsed,fixture_sha256=hashlib.sha256(fixture.read_bytes()).hexdigest(),output_sha256=hashlib.sha256(result).hexdigest(),**values)
   if w is None:w=csv.DictWriter(f,fieldnames=list(r),lineterminator='\n');w.writeheader()
   w.writerow(r);f.flush()
  print(c['file'], 'all 3 tests verified',flush=True)
