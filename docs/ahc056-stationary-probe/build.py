from pathlib import Path
import argparse,concurrent.futures,hashlib,subprocess
p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('out',type=Path);p.add_argument('arms',nargs='+');a=p.parse_args()
p=Path(__file__).resolve().parent;a.out.mkdir(exist_ok=True,parents=True)
raw=(a.source/'base.cpp').read_bytes()
assert hashlib.sha256(raw).hexdigest()=='f3338c6933bbda16e733eb057de56665a964bf3803e3d7fb48d01308b1ffa26d'
def make(name):
 s=raw.decode()
 md={'more':1,'random':2,'stop':3,'window':4,'double':5,'shadow':6,'rescue':7,'unit':0,'fixed':0}
 if name!='base':
  s=s.replace('constexpr char letters[]="UDLR";','constexpr char letters[]="UDLRS";',1)
  q=s.index('struct ReuseProbe056 {');w=s.index('struct WildCompile {');end=s.index('struct Stats056 {')
  before=s[:q];probe=s[q:w];wild=s[w:end];after=s[end:]
  probe='template<class RoadT=Road056,int DirN=4> '+probe.replace('*4','*DirN').replace('const Road056* road=nullptr','const RoadT* road=nullptr')
  nf='    Program compile(Problem& p,int Q,int style,const Road056* road=nullptr,int cap=INT_MAX,int guard=0){'
  assert wild.count(nf)==1
  wild=wild.replace('*4','*DirN')
  wild=wild.replace('previous_quality(i,v,previous,r.q,r.c)*DirN','previous_quality(i,v,previous,r.q,r.c)*4')
  wild=wild.replace(nf,'    int stay_failure=-1;\n    template<class RoadT=Road056,int DirN=4> Program compile(Problem& p,int Q,int style,const RoadT* road=nullptr,int cap=INT_MAX,int guard=0){',1)
  wild=wild.replace('        ++attempts;','        ++attempts;stay_failure=-1;',1)
  wild=wild.replace('if(load[opt]>=cap){a.C=INT_MAX/4;return a;}','if(load[opt]>=cap){stay_failure=i;a.C=INT_MAX/4;return a;}',1)
  wild=wild.replace('        ReuseProbe056 probe{','        ReuseProbe056<RoadT,DirN> probe{',1)
  s=before+probe+wild+after
  marker='static int solve056(Clock::time_point begin) {';assert s.count(marker)==1
  s=s.replace(marker,(p/'stay.part').read_text()+'\n'+marker,1)
  if name in ('unit','fixed'):
   s=s.rsplit('int main(){return solve056(Clock::now());}',1)[0]+(p/f'{name}.part').read_text()
  else:
   k='        if(AHC056_TRACE)cerr<<"WILD "'
   assert s.count(k)==1
   s=s.replace(k,'        stay56::apply(p,best,dist,road,w,qmax,min(begin+chrono::milliseconds(1830),Clock::now()+chrono::milliseconds(72)),'+str(md[name])+');\n'+k,1)
   z='<<best.cost()<<\' \'<<len<<\' \''
   assert s.count(z)==1
   s=s.replace(z,'<<best.cost()<<\' \'<<f.length<<\' \'',1)
 f=a.out/f'{name}.cpp';f.write_text(s)
 subprocess.run(['g++','-std=gnu++23',f,'-o',a.out/name],check=True)
with concurrent.futures.ThreadPoolExecutor(max_workers=2)as e:list(e.map(make,a.arms))
