"""Prepare CPU controls, optimized front end, and a posterior-only prior study."""
from pathlib import Path
import argparse,hashlib
p=argparse.ArgumentParser();p.add_argument('--fixed');p.add_argument('--source',default='scale')
p.add_argument('--out',type=Path,default=Path('extra-research/high/fast.cpp'));a=p.parse_args()
here=Path('extra-research/high')
t=(here/(a.source+'.cpp')).read_text()
def rep(x,y):
 global t
 assert t.count(x)==1,(x,t.count(x))
 t=t.replace(x,y)
rep('inline std::string high_name;', '''inline std::string high_name;
inline bool faster=false, shortcuts=false, precise=false, close=false;
inline int volume=35;
inline bool lowNoise=false;''')
rep('    high_name=arm;', '''    high_name=arm;
    if(arm=="w42")volume=42;
    if(arm=="w48")volume=48;
    if(arm=="w51")volume=51;
    if(arm=="w54")volume=54;
    if(arm=="w55")volume=55;
    if(arm=="f1"||arm=="f2"||arm=="f3"||arm=="f4"||arm=="normal"||arm=="echo"||arm=="echoFast"){
        faster=true;
        shortCuts: ;
        shortcuts=arm=="f2"||arm=="f3"||arm=="f4"||arm=="normal"||arm=="echoFast";
        precise=arm=="f3"||arm=="f4"||arm=="normal"||arm=="echoFast";
        close=arm=="f4";
        lowNoise=arm=="normal";
        arm=(arm=="echo"||arm=="echoFast")?"both":"exact";
    }
    if(arm=="noGauge")arm="exact";'''.replace('        shortCuts: ;\n',''))
rep('    const int limit=rich?35:22;', '    const int limit=rich?hinge::volume:22;')
rep('const int k=min<int>(40,tmp.size());','const int k=min<int>(max(40,hinge::volume+5),tmp.size());')
rep('''    const double sg=std::sqrt(gv);
    using J=forest025::JointGain;''','''    const double sg=std::sqrt(gv);
    const uint64_t done=p.T&p.F;
    using J=forest025::JointGain;''')
rep('''        auto [t1,t2]=expression(p,j,0);''','''        if(hinge::faster&&done&&!(done&bit))continue;
        auto [t1,t2]=expression(p,j,0);''')
rep('''            const double ratio=J::quadrant(a,c,rho);
            double both=jointProb(a,c,rho);
            double gt=jointProb(z,a,(vt+cross)/(st*sg));
            double gf=jointProb(z,c,(vr+cross)/(sr*sg));''','''            // One bivariate integral for the two-signed product and joint mass.
            const double both=jointProb(a,c,rho);
            const double ratio=[&]{
                if(!hinge::faster)return J::quadrant(a,c,rho);
                const double s=sqrt(1.-rho*rho);
                const double hb=(c-rho*a)/s,ha=(a-rho*c)/s;
                const double ap=J::phi(a);
                return max(0.,(a*c+rho)*both+c*ap*J::Phi(hb)+a*J::phi(c)*J::Phi(ha)+s*ap*J::phi(hb));
            }();
            double gt=0.,gf=0.;
            if(!hinge::faster||k!=1||l!=1){
                if(!hinge::faster||l!=1)gt=jointProb(z,a,(vt+cross)/(st*sg));
                if(!hinge::faster||k!=1){
                    if(hinge::shortcuts&&l!=1)
                        gf=clamp(J::Phi(z)+both-gt,0.,1.);
                    else gf=jointProb(z,c,(vr+cross)/(sr*sg));
                }
            }''')
rep('''        const double vt=hinge::fullvar?forest025::contrastVar(t1,t2,model):var(t1,t2,model);
        const double vr=hinge::fullvar?forest025::contrastVar(r1,r2,model):var(r1,r2,model);''','''        double vt=hinge::fullvar?forest025::contrastVar(t1,t2,model):var(t1,t2,model);
        double vr=hinge::fullvar?forest025::contrastVar(r1,r2,model):var(r1,r2,model);
        if(hinge::precise){
            const double floor=hinge::lowNoise?2.5e-7:1.e-8;
            vt=max(floor,vt);
            vr=max(floor,vr);
        }''')
# Dominant floor at 1e-7: only use a smaller floor in the ablation that also
# removes the caller's floor for pricing. No changes to the solved trajectory
# are expected for f1; f2-f4 are statistical models, not exact substitutes.
i=t.index('double contrastVar(Set a,Set b,const Moments& m) {');j=t.index('struct JointGain',i)
raw=t[i:j];assert raw.count('max(1.e-7,v)')==1
t=t[:i]+raw.replace('max(1.e-7,v)','max(hinge::precise?1.e-10:1.e-7,v)')+t[j:]
rep('        const auto z=row.factor.project(m,v,row.s,.0005,damping);','        const auto z=row.factor.project(m,v,row.s,highTiny?.0001:.0005,damping);')
rep('struct EP {','inline bool highTiny=false;\nstruct EP {')
rep('        close=arm=="f4";','        close=arm=="f4";highTiny=close;')
if a.fixed:
 rep('int main(int argc, char** argv) {','int main() {')
 rep('std::string(argv[0]).substr(std::string(argv[0]).find_last_of("/")+1)','"'+a.fixed+'"')
a.out.write_text(t);print(a.out,hashlib.sha256(t.encode()).hexdigest())
