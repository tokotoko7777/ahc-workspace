from pathlib import Path
import argparse,concurrent.futures,hashlib,subprocess
p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('out',type=Path);p.add_argument('arms',nargs='+');a=p.parse_args()
p=Path(__file__).resolve().parent;a.out.mkdir(exist_ok=True,parents=True)
raw=(a.source/'base.cpp').read_bytes()
assert hashlib.sha256(raw).hexdigest()=='f3338c6933bbda16e733eb057de56665a964bf3803e3d7fb48d01308b1ffa26d'
def make(name):
 s=raw.decode()
 md={'more':1,'fixedshort':2,'square':3,'local':4,'layer':5,'shadow':6,'mix':7,'multi':8,'unit':0,'fixed':0,'priceunit':0,'pairunit':0,'pricedShort':9,'pricedLayer':10,'pricedMix':11,'pricedPair':12,'rescue':13,'rescueRandom':14,'rescueNear':15}
 if name!='base':
  s=s.replace('struct ReuseProbe056 {','template<class RoadT=Road056> struct ReuseProbe056 {',1)
  s=s.replace('    const Road056* road=nullptr;\n    int seek(', '    const RoadT* road=nullptr;\n    int seek(',1)
  nf='    Program compile(Problem& p,int Q,int style,const Road056* road=nullptr,int cap=INT_MAX,int guard=0){'
  assert s.count(nf)==1
  s=s.replace(nf,'    template<class RoadT=Road056> Program compile(Problem& p,int Q,int style,const RoadT* road=nullptr,int cap=INT_MAX,int guard=0){',1)
  s=s.replace('        ReuseProbe056 probe{','        ReuseProbe056<RoadT> probe{',1)
  s=s.replace('    template<class RoadT=Road056> Program compile(', '    int cap_failure_index=-1;\n    template<class RoadT=Road056> Program compile(',1)
  s=s.replace('        ++attempts;', '        ++attempts;cap_failure_index=-1;',1)
  s=s.replace('if(load[opt]>=cap){a.C=INT_MAX/4;return a;}','if(load[opt]>=cap){cap_failure_index=i;a.C=INT_MAX/4;return a;}',1)
  marker='static int solve056(Clock::time_point begin) {';assert s.count(marker)==1
  s=s.replace(marker,(p/'slack.part').read_text()+'\n'+(p/'priced.part').read_text()+'\n'+(p/'rescue.part').read_text()+'\n'+marker,1)
  if name in ('unit','fixed','priceunit','pairunit'):
   s=s.rsplit('int main(){return solve056(Clock::now());}',1)[0]+(p/f'{name}.part').read_text()
  else:
   k='        if(AHC056_TRACE)cerr<<"WILD "'
   assert s.count(k)==1
   s=s.replace(k,'        slack56::'+('applyRescue' if md[name]>=13 else 'applyPriced' if md[name]>=9 else 'apply')+'(p,best,dist,road,w,qmax,min(begin+chrono::milliseconds(1830),Clock::now()+chrono::milliseconds(72)),'+str(md[name])+');\n'+k,1)
   z='<<best.cost()<<\' \'<<len<<\' \''
   assert s.count(z)==1
   s=s.replace(z,'<<best.cost()<<\' \'<<f.length<<\' \'',1)
 f=a.out/f'{name}.cpp';f.write_text(s)
 subprocess.run(['g++','-std=gnu++23',f,'-o',a.out/name],check=True)
with concurrent.futures.ThreadPoolExecutor(max_workers=2)as e:list(e.map(make,a.arms))
