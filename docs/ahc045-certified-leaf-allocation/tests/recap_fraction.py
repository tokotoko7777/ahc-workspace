import argparse,csv,hashlib,json
from fractions import Fraction
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('directory',type=Path)
args=p.parse_args()
d=args.directory
summary=json.loads((d/'summary.json').read_text())
rows=[r for f in sorted(d.glob('cases-*.csv')) for r in csv.DictReader(f.open())]
base=[int(r['common_best']) for r in rows]
assert len(rows)==len({r['seed'] for r in rows})==summary['cases']==3000
assert sum(int(r['common_best'])!=int(r['archive_best']) for r in rows)==summary['changed_case_minima']
assert sum(int(r['late_actions']) for r in rows)==summary['late_actions']
assert all(r['exact_small']==r['eligible_small'] and int(r['queries'])<=400 and float(r['final_wall'])<2 for r in rows)
def round_case(b,v):
    if v<=0:return 0
    f=Fraction(10**9*b,v)
    k,r=divmod(f.numerator,f.denominator)
    return k+(2*r>=f.denominator)
sums={name:sum(round_case(b,int(r[name])) for b,r in zip(base,rows,strict=True)) for name in ['boundary','candidate','nikaj_raw']}
assert sums=={'boundary':summary['common']['arm_scores']['boundary'],
              'candidate':summary['common']['arm_scores']['candidate'],
              'nikaj_raw':summary['common']['historical_winner_nikaj']}
ds=[(100*(int(r['candidate'])/int(r['boundary'])-1),int(r['candidate'])-int(r['boundary']),r['file'],int(r['m']),int(r['l']),int(r['w'])) for r in rows]
s={'independent_rational_sums':sums,'delta':sums['candidate']-sums['boundary'],'positive_candidate_cases':len(rows),
   'archived_winner_nonpositive_cases':sum(int(r['nikaj_raw'])<=0 for r in rows),
   'maximum_absolute_loss_cases':sorted(ds,key=lambda x:(-x[1],x[2]))[:5],
   'maximum_relative_loss_cases':sorted(ds,key=lambda x:(-x[0],x[2]))[:5],
   'cohort_basis_sha':hashlib.sha256(','.join(map(str,base)).encode()).hexdigest()}
print(json.dumps(s,indent=2))
