"""Independent rollout with exact-trajectory speedups and cross propagation."""
from pathlib import Path
import argparse,hashlib
p=argparse.ArgumentParser()
p.add_argument('--out',type=Path,default=Path('extra-research/high/mix.cpp'))
p.add_argument('--fixed');a=p.parse_args()
here=Path('extra-research/high');t=(here/'fast.cpp').read_text()
assert hashlib.sha256(t.encode()).hexdigest()=='9c5184d0fd44f693486269248746a5ff450c5652f5d91c1b1f57e483236bbd32'
def rep(x,y):
 global t
 assert t.count(x)==1,(x,t.count(x))
 t=t.replace(x,y)
s=(here/'lattice.py').read_text()
s=s[s.index("rep('    vector<uint64_t> above,below;'"):]
# Macro generator preserves all earlier measured variants.
s='\n'.join(line for line in s.splitlines()if not line.startswith("rep('    const int limit=rich?"))
exec(s)
rep('inline bool faster=false, shortcuts=false, precise=false, close=false;','''inline bool faster=false, shortcuts=false, precise=false, close=false;
inline bool fastOrder=false;''')
rep('    high_name=arm;', '''    high_name=arm;
    if(arm=="fastCross"||arm=="fastTape"||arm=="step35"||arm=="step39"
         ||arm=="step47"||arm=="stepCut"||arm=="stepNoX"||arm=="stepNoPrice"
         ||arm=="stepFast"||arm=="stepOldVar"||arm=="tape"||arm=="direct"){
        faster=true;fastOrder=arm!="tape"&&arm!="direct";
        cross_side=arm!="stepNoX";
        if(arm!="step35"&&arm!="fastCross")volume=39;
        if(arm=="step47")volume=47;
        if(arm=="stepCut")anchors=true;
        if(arm=="stepFast")shortcuts=true;
        if(arm=="stepOldVar")scale=true;
        if(arm=="tape"||arm=="fastCross"||arm=="fastTape")arm="both";
        else if(arm=="stepNoPrice")arm="sites";
        else arm="exact";
    }''')
rep('    cross_side=arm=="cross"||arm=="anchors"||arm=="crossSeed";','''    cross_side|=arm=="cross"||arm=="anchors"||arm=="crossSeed";''')
rep('    anchors=arm=="anchors";','''    anchors|=arm=="anchors";''')
rep('    if(exact||scale||cross_side)arm="both";','''    if(exact||scale||(cross_side&&arm!="sites"))arm="both";''')
rep('''    if(hinge::cross_side){
        fill_n(p.complementAbove.begin(),n,0ull);''','''    struct Key { Set items; unsigned char cnt=0; array<unsigned char,100> ranks; };
    array<Key,64> regular, flipped;
    const bool fast=hinge::fastOrder&&strict;
    if(fast){
        for(int i=0;i<n;++i) {
            auto& a=regular[i];auto& b0=flipped[i];
            a.items=p.node[i].p;b0.items=p.all.cut(a.items);
            for(int id:ordered){
                auto& z=a.items.contains(Set::one(id))?a:b0;
                z.ranks[z.cnt++]=b.rank[id];
            }
        }
    }
    auto gt=[&](const Key& u,const Key& v){
        if(u.cnt<v.cnt)return false;
        const auto over=v.items.cut(u.items);
        if(!over)return u.items!=v.items;
        if(u.cnt>10&&u.items.cut(v.items).size()>10)return false;
        for(int k=0;k<v.cnt;++k)if(u.ranks[k]<v.ranks[k])return false;
        return true;
    };
    auto orderedHeavy=[&](int i,int j,bool flip,bool rev){
        const Set x=p.node[i].p,y=flip?p.all.cut(p.node[j].p):p.node[j].p;
        auto fallback=[&]{return rev?chain025::strictly_heavier(y,x,b.rank):chain025::strictly_heavier(x,y,b.rank);};
        if(!fast)return fallback();
        auto& v=flip?flipped[j]:regular[j];
        const bool now=rev?gt(v,regular[i]):gt(regular[i],v);
#ifdef HINGE_CHECK_ORDER
        assert(now==fallback());
#endif
        return now;
    };
    if(hinge::cross_side){
        fill_n(p.complementAbove.begin(),n,0ull);''')
rep('if(chain025::strictly_heavier(x,y,b.rank)){\n                p.complementBelow','if(orderedHeavy(i,j,true,false)){\n                p.complementBelow')
rep('}else if(chain025::strictly_heavier(y,x,b.rank)){\n                p.complementAbove','}else if(orderedHeavy(i,j,true,true)){\n                p.complementAbove')
rep('if(chain025::strictly_heavier(p.node[i].p,p.node[j].p,b.rank)){','if(orderedHeavy(i,j,false,false)){')
rep('}else if(chain025::strictly_heavier(p.node[j].p,p.node[i].p,b.rank)){','}else if(orderedHeavy(i,j,false,true)){')
rep('if(hinge::cross_side)cerr<<"H25C "', 'if(H25_LOG&&hinge::cross_side)cerr<<"H25C "')
if a.fixed:
 rep('int main(int argc, char** argv) {','int main() {')
 rep('std::string(argv[0]).substr(std::string(argv[0]).find_last_of("/")+1)','"'+a.fixed+'"')
a.out.write_text(t);print(a.out,hashlib.sha256(t.encode()).hexdigest())
