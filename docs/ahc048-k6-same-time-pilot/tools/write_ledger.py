"""Write prospective seed IDs and schedules. No generator, solver, scorer, or clock calls."""
from pathlib import Path
from hashlib import sha256
from itertools import chain
import csv,json,sys
out=Path(sys.argv[1]);out.mkdir(parents=True,exist_ok=False)
tag='AHC048/K6-q30-optin/same-boundary-pilot/v1/20261217'
A=tuple('ABD'),tuple('BDA'),tuple('DAB')
O=('A1 D1 D2 A2','D2 A2 A1 D1')
groups=[
 ('natural',6,None,None,16,4),
 ('boundary',6,16006,None,4,4),
 ('highD-boundary',6,16006,10000,2,2),
 ('highD-long',6,64000,10000,2,2),
 ('off-k5-boundary',5,14005,None,2,2),
 ('off-k6-minus',6,16005,None,2,2),
 ('off-k6-short',6,4000,None,2,2),
]
rows=[]
for group,k,t,d,n,_ in groups:
 for i in range(n):
    s=int.from_bytes(sha256(f'{tag}/{group}/{i}'.encode()).digest()[:8],'big')
    rows.append(dict(group=group,index=i,seed=s,K=k,T=t if t is not None else '',D=d if d is not None else ''))
assert len(rows)==len({r['seed'] for r in rows})==30
def csv_write(file,rr):
 with (out/file).open('w') as f:
    w=csv.DictWriter(f,list(rr[0]),lineterminator='\n');w.writeheader();w.writerows(rr)
csv_write('seed-ledger.csv',rows)
angles=[]
for i,q in enumerate(('natural','boundary','highD')):
 for j in range(4):angles.append(dict(layer=q,selected_index=j,live_order=' '.join(A[(i+j)%3]),
    fixed='B work1 with prefix',logical_clock='B-record B-replay D-replay' if q=='boundary' and j==0 else ''))
for q in ('off-k5-boundary','off-k6-minus','off-k6-short'):
 for j in range(2):angles.append(dict(layer=q,selected_index=j,live_order=O[j],fixed='A D work30',
    logical_clock='A-record A-replay D-replay' if j==0 else ''))
for pos in range(3):assert all(sum(x['live_order'].split()[pos]==a for x in angles[:12])==4 for a in 'ABD')
assert len(angles)==18 and sum(len(x['live_order'].split()) for x in angles)==60
csv_write('arm-order.csv',angles)
t={
 'state':'UNRUN / wait for parent approval after K5 formal',
 'tag':tag,
 'formal_seed_digest':'e93b5367e87f49c8fe325dbeb0f8daa331d23481c1eb533ff032c7978e39ae04',
 'solvers':{
    'A':{'source_sha':'3d4b8fcac6c8722643e51f2bd155e3c1524edea9711ef5cd01fcd226dcffe589',
         'pinned_binary':'deb17cb4dd902e1ba7965cdc24775c2c6796af1b972dc9baf1acc8064b362767','cli':['k5-portfolio','0']},
    'B':{'source_sha':'c66a9be2d18df6abcae7b46edabd3321748ae28039623d8ee3caeb6ff7982919',
         'binary':'freeze after explicit approval','cli':['k6-shadow','0']},
    'D':{'source_sha':'c66a9be2d18df6abcae7b46edabd3321748ae28039623d8ee3caeb6ff7982919',
         'binary':'identical file to B','cli':['k6-portfolio','0']}},
 'active':{'natural_rule':'first 4 of 16, gen order, T>=16006','boundary':4,
           'highD_boundary':2,'highD_long':2,'other':{'K5_T14005':2,'K6_T16005':2,'K6_T4000':2}},
 'time_policy':{'solver_deadline_ms':2400,'k6_candidate_prefix_ms':160,'pilot_live_guard_s':2.60,
     'bootstrap_seed':660482019,'bootstrap_reps':20000,'ratio_gates':[0.002,0.002,0.02]},
 'counts':{'seed_plan':30,'applicable_cases':12,'off_cases':6,'live_outputs':60,'fixed_off_outputs':12,
     'fixed_candidate_outputs':12,'clock_outputs':12},
 'official_tools_zip_sha':'109dae9526eb761204d32060e6c8ef791688809be9eea5d1d9821ff1e5c402eb',
 'independent_sources':{'bfs_py':'da25a67c84c62bda7ee7a588f757b444f2a16fd96201b7735026128a509a1906',
     'bitset_py':'b9c87c7cf32b2d0ad7bd878658cada6324e5021afa277b7a5de2e567ae7b157e'},
}
(out/'specification.json').write_text(json.dumps(t,indent=2,sort_keys=True)+'\n')
print('Static prereg only:',len(rows),'seed IDs,',len(angles),'selected case slots, 96 planned outputs')
