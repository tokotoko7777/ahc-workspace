from evidence import *
def annotate(p):
 z=summary(p)
 delta=sorted(int(y['score'])-int(x['score'])for x,y in p)
 z.update(p95=delta[math.ceil(.95*len(delta))-1],p99=delta[math.ceil(.99*len(delta))-1],
          top5_bad=sum(max(0,w)for w in delta[-5:]),
          losses_100k=sum(x>100000 for x in delta),losses_500k=sum(x>500000 for x in delta))
 for k,rows in zip(['old','new'],zip(*p)):
  z['distinct_'+k]=sum(int(r['Q'])-int(r['repeat'])for r in rows)
  z['Q_'+k]=sum(int(r['Q'])for r in rows)
  z['lower_'+k]=sum(int(r['score'])==r['bound']for r in rows)
  z['parity_'+k]=sum(int(r['score'])<=51 for r in rows)
 z['distinct_ratio']=z['distinct_new']/z['distinct_old']
 z['cpu_ratio']=z['cpu_new']/z['cpu_old']
 return z
if __name__=='__main__':
 m=json.loads(Path('FREEZE.json').read_bytes());validate(m)
 arms=m['arms'];checks={};records={};D={};rhash={};largest={k:0. for k in arms};guard={k:[] for k in arms[:-1]}
 for tag,n in m['panels'].items():
  d=audit(tag,tag,n,arms)
  rhash[tag]=sha(Path('results',tag+'.csv').read_bytes())
  records[tag]=len(arms)*n
  for arm in arms:
   largest[arm]=max(largest[arm],max(float(z['wall'])for z in d[arm].values()))
   for r in d[arm].values():
    if eligible(r):
     n0,d0,q,*w=map(int,Path('dev',tag,r['file']+'.txt').read_bytes().split())
     assert d0==2
     r['bound']=1+50*max(sum(w)%2,2*max(w)-sum(w));assert int(r['score'])>=r['bound']
  D[tag]=d
  for ref in arms[:-1]:guard[ref].extend(paired(d,ref,'solver',lambda x:not eligible(x)))
 totals={};panels={};groups={};inactive={}
 for ref in arms[:-1]:
  allp=[];panels[ref]={}
  for tag,d in D.items():
   p=paired(d,ref,'solver')
   if p:panels[ref][tag]=annotate(p)
   if tag.startswith('hold'):allp.extend(p)
  totals[ref]=annotate(allp)
  groups[ref]={}
  for band in ('low','mid','high'):
   t=annotate([(a,b)for a,b in allp if a['band']==band])
   groups[ref][band]=t
   if ref!='matched':checks[ref+'_'+band]=t['geo']<1 and t['win']>t['loss']
  if ref!='matched':
   checks[ref+'_active']=passed(totals[ref])
   checks[ref+'_targeted']=passed(panels[ref]['hold-eligible'])
  inactive[ref]=summary(guard[ref])
  checks[ref+'_unchanged']=inactive[ref]['same']==inactive[ref]['n']
 stress=panels['base']['stress'];checks['endpoint']=stress['absolute_ratio']<=1.05 and stress['win']>stress['loss']
 checks['timeout']=max(largest.values())<1.85
 checks['matched']=.90<=totals['matched']['distinct_ratio']<=1.10 and .75<=totals['matched']['cpu_ratio']<=1.25
 dct=dict(eligible=all(checks.values()),checks=checks,aggregate=totals,bands=groups,panels=panels,protected=inactive,
   source_sha256=m['source_sha256'],binary_sha256=m['binary_sha256'],freeze_sha256=sha(Path('FREEZE.json').read_bytes()),
   results_sha256=rhash,maxwall=largest,records=records,distinct_cases=check_partition())
 Path('gate.json').write_text(json.dumps(dct,indent=2)+'\n')
 print(json.dumps(dict(eligible=dct['eligible'],checks=checks,aggregate=totals,maxwall=largest),indent=2))
