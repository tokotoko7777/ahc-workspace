#!/usr/bin/env python3
from pathlib import Path
import argparse,csv,collections as C,re,json
p=argparse.ArgumentParser();p.add_argument('scored',type=Path);p.add_argument('out',type=Path)
a=p.parse_args()
R=[x for f in sorted(a.scored.glob('audit-*.csv')) for x in csv.DictReader(f.open())]
assert len(R)==2000 and all(x['status']=='ok' for x in R)
for x in R:
 x['delta_rel']=int(x['new_relative'])-int(x['old_relative'])
 x['delta_abs']=int(x['new_abs_valid'])-int(x['old_cost'])
 f=a.scored/('worker-'+x['worker'])/(x['file']+'.err')
 err=f.read_text()
 x['legacy_ready']=int(re.search(r'RENDER048 legacy (\d+)',err)[1])
 x['same_run_common_cost_diag']=int(re.search(r' common (\d+) ',err)[1])
 assert x['same_run_common_cost_diag']>=int(x['new_abs_valid'])
 x['old_fractional']=int(int(x['old_frac_splits'])>0)
rel=sorted([r for r in R if r['delta_rel']<0],key=lambda r:(r['delta_rel'],r['file']))
wall=sorted(R,key=lambda r:float(r['wall']),reverse=True)[:20]
for name,data in [('relative-regressions.csv',rel),('slowest.csv',wall)]:
 cols='file seed K T D worker status wall cpu old_fractional legacy_ready selected final_q old_cost new_abs_valid delta_abs old_relative new_relative delta_rel old_ops ops input_sha old_output_sha output_sha'.split()
 with (a.out/name).open('w') as f:
  w=csv.DictWriter(f,fieldnames=cols,lineterminator='\n',extrasaction='ignore')
  w.writeheader();w.writerows(data)
kind=C.Counter();loss=C.Counter()
for v in rel:
 k='old_fraction_unready' if v['old_fractional'] and not v['legacy_ready'] else 'other_integer'
 kind[k]+=1;loss[k]+=v['delta_abs']
z=dict(negative_relative=len(rel),regression_kind=kind,absolute_loss_by_kind=loss,
       fraction_ready=sum(r['legacy_ready'] for r in R),moving_chosen=sum(r['selected']=='1' for r in R),
       same_run_improvement_diagnostic_no_reference_replay=sum(r['same_run_common_cost_diag']-int(r['new_abs_valid']) for r in R))
(a.out/'diagnostics.json').write_text(json.dumps(z,indent=2)+'\n')
