from evidence import *
import sys
def load(panel,kind):
 return {(r['arm'],r['file']):r for r in csv.DictReader(Path('results',panel+'-'+kind+'.csv').open())}
def arm(panel,kind,name):
 t=load(panel,kind);r=[x for (k,f),x in t.items()if k==name]
 assert len(r)==(72 if panel=='A'else 120)
 return r
def bench(panel,kind='mix'):
 rows=load(panel,kind)
 return {k:summary(list(zip(arm(panel,'mix','solver'),arm(panel,kind,k),strict=True)))for k in dict.fromkeys(key[0]for key in rows)}
if __name__=='__main__':
 for e in ['A','B']:
  for tag in ('mix','controls'):
   if not Path('results',e+'-'+tag+'.csv').exists():continue
   for k,r in bench(e,tag).items():
    print(e,tag,k,*(r[a]for a in ('candidate','delta','trim','win','tie','loss')),round(r['geo'],4),round(r['cpu_new'],3),r['maxwall'])
