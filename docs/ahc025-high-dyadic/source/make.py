"""Experimental high-Q-only branch from the local frozen low/mid candidate."""
import argparse,hashlib
from pathlib import Path
ap=argparse.ArgumentParser()
ap.add_argument('--arm',choices=['all','adf','sites','fullvar','joint','both','same'],default='all')
ap.add_argument('--src',type=Path,default=Path('solver.cpp'))
ap.add_argument('--out',type=Path,default=Path('extra-research/high/develop.cpp'))
a=ap.parse_args()
t=a.src.read_text()
assert hashlib.sha256(t.encode()).hexdigest()=='62e1af6fa41a0b9771226fefd7b4944bba785dfb5099e3c19ef9d76f7d16e318'
def replace(x,y):
 global t
 assert t.count(x)==1,(x,t.count(x))
 t=t.replace(x,y)
if a.arm=='all':
 replace('int main() {','int main(int argc, char** argv) {') if 'int main() {'in t else replace('int main(){','int main(int argc,char** argv){')
 arm='std::string(argv[0]).substr(std::string(argv[0]).find_last_of("/")+1)'
else:arm='"'+a.arm+'"'
replace('inline EP ep;','''inline EP ep;
inline bool high=false, refresh=false, fullvar=false, joint=false;
inline void initHigh(bool supported,std::string_view arm,cert::Clock::time_point stop,int q){
    if(!supported)return;
    high=arm=="sites"||arm=="adf"||arm=="both";
    refresh=high&&arm!="adf";
    joint=arm=="joint"||arm=="both";
    fullvar=joint||arm=="fullvar";
    if(high){ep.until=stop;ep.sites.reserve(q);}
}
''')
replace('    if(hinge::active){hinge::ep.until=stop;hinge::ep.sites.reserve(q);}',f'''    if(hinge::active){{hinge::ep.until=stop;hinge::ep.sites.reserve(q);}}
    hinge::initHigh(!low&&d>=3,{arm},stop,q);''')
replace('    void observe(Moments& model,Set a,Set b,int sign){','''    void observeHigh(Moments& model,Set a,Set b,int sign,bool refresh){
        sites.push_back({a,b,sign,{}});
        project(model,sites.back(),1.);
        ++model.updates;
        if(!refresh||sites.size()%16)return;
        const unsigned n=unsigned(sites.size());
        const unsigned span=std::min(1024u,n&-n);
        const bool reverse=++rounds&1;
        for(unsigned k=0;k+1<span;++k){
            if(!(k&15)&&cert::Clock::now()>=until)break;
            const unsigned idx=reverse?n-2-k:n-span+k;
            project(model,sites[idx],.72);
        }
    }
    void observe(Moments& model,Set a,Set b,int sign){''')
replace('if(hinge::active)hinge::ep.observe(*model,l,r,result);','''if(hinge::active)hinge::ep.observe(*model,l,r,result);
                    else if(hinge::high)hinge::ep.observeHigh(*model,l,r,result,hinge::refresh);''')
replace('    Price q;\n    const auto n=p.size();','''    Price q;
    const auto n=p.size();
    const double gv=hinge::joint?forest025::contrastVar(p.H,p.L,model):0.;
    const double sg=std::sqrt(gv);
    using J=forest025::JointGain;
    auto jointProb=[](double a,double c,double r){
        return J::bivariate(a,c,clamp(r,-.998,.998));
    };''')
replace('        const double st=sqrt(var(t1,t2,model)),sr=sqrt(var(r1,r2,model));','''        const double vt=hinge::fullvar?forest025::contrastVar(t1,t2,model):var(t1,t2,model);
        const double vr=hinge::fullvar?forest025::contrastVar(r1,r2,model):var(r1,r2,model);
        const double st=sqrt(vt),sr=sqrt(vr);''')
replace('        q.compareJitter[j]=min(st*st,sr*sr);','''        q.compareJitter[j]=min(st*st,sr*sr);
        if(hinge::joint){
            // Strict G=H-L>0 is known by construction, never by this model.
            // Given T,F positive then G>0 is automatic. Thus the numerator
            // below is unconditional. The denominator conditions on current
            // knowledge, including G and whichever of T,F have a proof.
            const auto a=t/st,c=r/sr,z=(t+r)/sg;
            const auto cross=(gv-vt-vr)*.5;
            const auto rho=clamp(cross/(st*sr),-.998,.998);
            const double ratio=J::quadrant(a,c,rho);
            double both=jointProb(a,c,rho);
            double gt=jointProb(z,a,(vt+cross)/(st*sg));
            double gf=jointProb(z,c,(vr+cross)/(sr*sg));
            const auto known=k==1?(l==1?both:gt):(l==1?gf:J::Phi(z));
            const auto norm=max(.001,known);
            q.merit[j]=max(0.,ratio*st*sr/norm);
            q.probT[j]=k==1?1.:clamp((l==1?both:gt)/norm,0.,1.);
            q.probF[j]=l==1?1.:clamp((k==1?both:gf)/norm,0.,1.);
        }''')
a.out.write_text(t)
print(a.arm,a.out,hashlib.sha256(t.encode()).hexdigest())
