from pathlib import Path
import hashlib,argparse
p=argparse.ArgumentParser()
p.add_argument('--out',type=Path,default=Path('extra-research/high/scale.cpp'))
p.add_argument('--fixed')
p.add_argument('--lattice',action='store_true')
a=p.parse_args();here=Path('extra-research/high')
t=(here/'develop.cpp').read_text()
assert hashlib.sha256(t.encode()).hexdigest()=='b012dc58732833cd4da03130576d4ed0e817886c593280199975efc8eb7d58f9'
def rep(x,y):
 global t
 assert t.count(x)==1,(x,t.count(x))
 t=t.replace(x,y)
header=(here/'library/truncated_order_exp.hpp').read_text().replace('#pragma once\n','')
rep('namespace hinge {',header+'\nnamespace hinge {')
rep('inline bool high=false, refresh=false, fullvar=false, joint=false;', '''inline bool high=false, refresh=false, fullvar=false, joint=false;
inline bool exact=false, scale=false, warm=false, cross_side=false, anchors=false;
inline std::unique_ptr<ahc::truncated_order_exp> moment;
inline std::string high_name;''')
rep('    if(!supported)return;', '''    if(!supported)return;
    high_name=arm;
    exact=arm=="exact"||arm=="norm"||arm=="seed"||arm=="seedNorm"||arm=="inputOnly";
    scale=arm=="norm"||arm=="seedNorm"||arm=="scale";
    warm=arm=="seed"||arm=="seedNorm"||arm=="inputOnly";
    cross_side=arm=="cross"||arm=="anchors"||arm=="crossSeed";
    anchors=arm=="anchors";
    if(arm=="crossSeed")exact=scale=warm=true;
    if(exact||scale||cross_side)arm="both";''')
rep('            mean/=bucket.size();','''            mean/=bucket.size();
            if(hinge::warm){
                mean=0.;
                for(int i=0;i<int(bucket.size());++i)mean+=hinge::moment->mean[offset+i];
                mean/=bucket.size();
            }''')
rep('    Balancer b(n,d);','''    if(hinge::exact)hinge::moment=std::make_unique<ahc::truncated_order_exp>(n,double(n)/d);
    Balancer b(n,d);''')
rep('          scale.model=model.get();','''          if(hinge::exact&&hinge::high_name!="inputOnly")
              hinge::moment->copy_buckets(ordered,model->mean,model->C);
          if(hinge::scale)ahc::remove_scale(n,model->mean,model->C);
          scale.model=model.get();''')
if a.lattice:exec((here/'lattice.py').read_text())
if a.fixed:
 rep('int main(int argc, char** argv) {','int main() {')
 rep('std::string(argv[0]).substr(std::string(argv[0]).find_last_of("/")+1)','"'+a.fixed+'"')
a.out.write_text(t);print(a.out,hashlib.sha256(t.encode()).hexdigest())
