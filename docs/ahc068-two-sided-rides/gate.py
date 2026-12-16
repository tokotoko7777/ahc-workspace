"""Evaluate the published AHC068 gate on the two already scored heldout CSVs."""
import json,sys
from pathlib import Path
p=Path(sys.argv[1])
keys=['holdout','stress']
def take(d,k):
 return json.loads((p/((k+'-vs-speed' if d=='speed' else k)+'.json')).read_text())[k]['finalist']['overall']
r={q:take('speed',q) for q in keys}
old={q:take('old',q) for q in keys}
cases=sum(x['n'] for x in r.values());wins=sum(x['wtl'][0] for x in r.values())
assert cases==72 and r['holdout']['n']==48 and r['stress']['n']==24
within=max(x['max_s'] for x in r.values())<1.85
passed=within and wins>36 and all(x['gained']>0 and x['without_largest']>0 for x in r.values())
print(json.dumps(dict(passed=passed,cases=cases,wins=wins,max_wall_s=max(x['max_s'] for x in r.values()),
  primary_equal_time_vs_speed=r,secondary_equal_time_vs_frozen=old),indent=2))
