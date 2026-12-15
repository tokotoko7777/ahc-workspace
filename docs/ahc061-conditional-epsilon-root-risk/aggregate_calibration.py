import sys,math,csv,json
from collections import defaultdict
out=defaultdict(lambda:defaultdict(float))
cols=('n','nll','at_risk','event_nll','event_brier','event_tophit','value_weight','weighted_nll')
for row in csv.DictReader(open(sys.argv[1])):
  for k in ('all','two' if row['M']=='2' else 'multi',f"M={row['M']}",f"U={row['U']}"):
    z=out[(k,row['arm'])]
    for c in cols:z[c]+=float(row[c])
g={}
for (key,arm),v in out.items():
  g.setdefault(key,{})[arm]={'observations':int(v['n']),'nll':v['nll']/v['n'],'at_risk':int(v['at_risk']),
    'event_nll':v['event_nll']/v['at_risk'],'event_brier':v['event_brier']/v['at_risk'],
    'event_top':v['event_tophit']/v['at_risk'],'event_value_weighted_nll':v['weighted_nll']/v['value_weight']}
print(json.dumps(g,indent=2))
