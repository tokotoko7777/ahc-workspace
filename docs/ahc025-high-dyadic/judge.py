from evidence import *
m=json.loads(Path('FREEZE.json').read_bytes());validate(m)
arm=m['arm'];controls=['base',m['control']];allarms=controls+[arm]
groups={};allpairs={k:[]for k in controls};ok=True;protected=[]
for tag,n in [('hold-natural',168),('hold-eligible',96),('stress',48),('guard',24)]:
 d=audit(tag,tag,n,allarms)
 groups[tag]={}
 for ref in controls:
  r=paired(d,ref,arm);z=summary(r)if r else {}
  if tag.startswith('hold'):
   ok&=z['delta']<0 and z['trim']<0
   allpairs[ref].extend(r)
  if tag=='stress'and ref=='base':ok&=z['absolute_ratio']<=1.05
  groups[tag][ref]=z
  for x,y in paired(d,ref,arm,lambda r:not eligible(r)):
   if ref=='base':protected.append((x,y))
   ok&=x['output_sha']==y['output_sha']
 for t in allarms:ok&=max(float(x['wall'])for x in d[t].values())<1.85
allstats={k:summary(p) for k,p in allpairs.items()}
for z in allstats.values():ok&=passed(z)
preserved=summary(protected)
result=dict(eligible=ok,panels=groups,aggregate=allstats,protected=preserved,
 source_sha256=m['source_sha256'],binary_sha256=m['binary_sha256'],freeze_sha256=sha(Path('FREEZE.json').read_bytes()),distinct_cases=check_partition(),
 results_sha256={tag:sha(Path('results',tag+'.csv').read_bytes())for tag in groups})
Path('gate.json').write_text(json.dumps(result,indent=2)+'\n')
print(json.dumps(dict(eligible=ok,active=allstats,protected=preserved),indent=2))
