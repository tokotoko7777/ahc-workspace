from evidence import *
def extras(p):
 z=summary(p)
 delta=sorted(int(y['score'])-int(x['score'])for x,y in p)
 z.update(p95=delta[math.ceil(.95*len(delta))-1],p99=delta[math.ceil(.99*len(delta))-1],
          top5_bad=sum(max(0,w)for w in delta[-5:]))
 for k,rows in zip(['old','new'],zip(*p)):
  z['distinct_'+k]=sum(int(r['Q'])-int(r['repeat'])for r in rows)
  z['Q_'+k]=sum(int(r['Q'])for r in rows)
 z['distinct_ratio']=z['distinct_new']/z['distinct_old']
 z['cpu_ratio']=z['cpu_new']/z['cpu_old']
 return z
def stratify(p):
 tests={'q10_18':lambda n,d,q:q<18*n,'q18up':lambda n,d,q:q>=18*n,'d3_7':lambda n,d,q:d<8,'d8up':lambda n,d,q:d>=8}
 return {k:extras([(x,y)for x,y in p if test(int(x['N']),int(x['D']),int(x['Q']))])for k,test in tests.items()}
if __name__=='__main__':
 m=json.loads(Path('FREEZE.json').read_bytes());validate(m)
 arms=m['arms'];checks={};records={};D={};rhash={};largest={k:0. for k in arms};guard={k:[]for k in arms[:-1]}
 for tag,n in m['panels'].items():
  d=audit(tag,tag,n,arms)
  rhash[tag]=sha(Path('results',tag+'.csv').read_bytes())
  records[tag]=len(arms)*n
  for arm in arms:largest[arm]=max(largest[arm],max(float(z['wall'])for z in d[arm].values()))
  D[tag]=d
  for ref in arms[:-1]:guard[ref].extend(paired(d,ref,'solver',lambda x:not eligible(x)))
 totals={};panels={};groups={};inactive={}
 for ref in arms[:-1]:
  allp=[];panels[ref]={}
  for tag,d in D.items():
   p=paired(d,ref,'solver')
   if p:panels[ref][tag]=extras(p)
   if tag.startswith('hold'):
    allp.extend(p)
    r=panels[ref][tag];checks[ref+'_'+tag]=r['delta']<0 and r['trim']<0
  totals[ref]=extras(allp);groups[ref]=stratify(allp)
  checks[ref+'_active']=passed(totals[ref])
  inactive[ref]=summary(guard[ref])
  checks[ref+'_unchanged']=inactive[ref]['same']==inactive[ref]['n']
 checks['endpoint']=panels['base']['stress']['absolute_ratio']<=1.05
 checks['timeout']=max(largest.values())<1.85
 checks['matched']=any(.90<=z['distinct_ratio']<=1.10 and .80<=z['cpu_ratio']<=1.20 for z in (totals['oldwork'],totals['strong']))
 dct=dict(eligible=all(checks.values()),checks=checks,aggregate=totals,bands=groups,panels=panels,protected=inactive,
   source_sha256=m['source_sha256'],binary_sha256=m['binary_sha256'],freeze_sha256=sha(Path('FREEZE.json').read_bytes()),
   results_sha256=rhash,maxwall=largest,records=records,distinct_cases=check_partition())
 Path('gate.json').write_text(json.dumps(dct,indent=2)+'\n')
 print(json.dumps(dict(eligible=dct['eligible'],checks=checks,aggregate=totals,maxwall=largest),indent=2))
