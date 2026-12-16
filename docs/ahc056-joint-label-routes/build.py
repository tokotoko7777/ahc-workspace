from pathlib import Path
import argparse,concurrent.futures,hashlib,subprocess
p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('out',type=Path);p.add_argument('arms',nargs='+');a=p.parse_args()
p=Path(__file__).resolve().parent;a.out.mkdir(exist_ok=True,parents=True)
pin='f27f23a0c4dbcedc940a0adc9eaafa7b1be77382199ca47f295dad9cddc9aae7'
raw=(a.source/'base.cpp').read_bytes();assert hashlib.sha256(raw).hexdigest()==pin
def one(name):
 s=raw.decode()
 if name in ('more','more-prior'):
   s=(a.source/'more-prior.cpp').read_text()
 elif name=='more255':
   s=s.replace('#define WILD_MS 255','#define WILD_MS 335',1).replace('milliseconds(1660)','milliseconds(1740)')
 elif name!='base':
   modes={'shadow':1,'single':2,'simul':3,'joint':4,'pressure':5,'fixed':0,'unit':49,'adaptStatic':10,'adaptShadow':11,'adaptSingle':12,'adaptJoint':13,'adaptJointCap':14,'adaptCap':15,'adaptPrune':17,'adaptIndep':18,'adaptiveFixed':19,'varStatic':20,'varShadow':21,'varSingle':22,'varJoint':23,'varJointCap':24,'varCap':25,'varPrune':27,'varIndep':28,'chooseCap':39,'chooseJoint':40,'chooseIndep':41,'chooseSolo':42,'choosePressure':43,'refreshCap':44,'refreshJoint':45}
   mode=modes[name]
   s=s.replace('    vector<int> leg,start;','    vector<int> leg,start;\n    const vector<int>* fixed=nullptr;',1)
   s=s.replace('        if(ds[j][dest]!=need+1)return;','''        if(ds[j][dest]!=need+1)return;
        if(fixed){
            int v=(*fixed)[i];
            if(ds[j][v]==need&&find(p.adj[dest].begin(),p.adj[dest].end(),v)!=p.adj[dest].end())
              visit(v,dir(v,dest));
            return;
        }''',1)
   marker='static int solve056(Clock::time_point begin) {'
   assert s.count(marker)==1
   s=s.replace(marker,(p/'joint.part').read_text()+'\n'+marker,1)
   h='        if(AHC056_TRACE)cerr<<"WILD "'
   assert s.count(h)==1
   if mode>=10:
       s=s.replace('    const vector<int>* fixed=nullptr;','    const vector<int>* fixed=nullptr;\n    const vector<char>* pin=nullptr;',1)
       s=s.replace('        if(fixed){','        if(fixed&&(!pin||(*pin)[j])){',1)
       opt='            auto visit_q=[&](int q){'
       assert s.count(opt)==1
       s=s.replace(opt,opt+'\n                if(guard==3&&load[q]>=cap)return;',1)
       header='    Program compile(Problem& p,int Q,int style,const Road056* road=nullptr){'
       assert s.count(header)==1
       s=s.replace(header,'    int64_t guard_redirect=0,guard_visits=0;\n    Program compile(Problem& p,int Q,int style,const Road056* road=nullptr,int cap=INT_MAX,int guard=0){',1)
       tag='            int c=load[opt]++;'
       assert s.count(tag)==1
       s=s.replace(tag,'''            if(guard){
                ++guard_visits;
                if(guard==2&&load[opt]>=cap&&load[least]<cap){opt=least;++guard_redirect;}
                if(load[opt]>=cap){a.C=INT_MAX/4;return a;}
            }
'''+tag,1)
       s=s.replace(marker,(p/('adaptive-v0.part' if mode<19 else 'adaptive-v1.part' if mode<30 else 'adaptive-v2.part' if mode<44 else 'adaptive.part')).read_text()+'\n'+marker,1)
       if name in ('adaptiveFixed','unit'):
           s=s.rsplit('int main(){return solve056(Clock::now());}',1)[0]+(p/('adaptive_fixed.part' if name=='adaptiveFixed' else 'unit.part')).read_text()
       else:
           s=s.replace(h,'        joint56::adapt(p,best,dist,qmax,min(begin+chrono::milliseconds(1740),Clock::now()+chrono::milliseconds(80)),'+str(mode-30 if mode>=39 else mode%10)+',w,road);\n'+h,1)
   elif mode:
       s=s.replace(h,'        joint56::apply(p,best,dist,qmax,min(begin+chrono::milliseconds(1740),Clock::now()+chrono::milliseconds(80)),'+str(mode)+',w,road);\n'+h,1)
   if name=='fixed':
       ext=(p/'fixed.part').read_text()
       s=s.rsplit('int main(){return solve056(Clock::now());}',1)[0]+ext
 f=a.out/f'{name}.cpp';f.write_text(s)
 subprocess.run(['g++','-std=gnu++23',f,'-o',a.out/name],check=True)
with concurrent.futures.ThreadPoolExecutor(max_workers=2) as t:list(t.map(one,a.arms))
