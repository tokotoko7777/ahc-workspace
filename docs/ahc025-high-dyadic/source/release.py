"""Turn a development arm into a static single-file solver. No input-specific tuning."""
from pathlib import Path
import hashlib,argparse
p=argparse.ArgumentParser()
p.add_argument('--arm',choices=['both','f1','fastTape','step35','step39','step47','stepCut'],required=True)
p.add_argument('--out',type=Path,required=True)
a=p.parse_args();here=Path('extra-research/high')
simple=a.arm in ('both','f1')
is_exact=a.arm not in ('both','fastTape')
vol={'f1':35,'both':35,'fastTape':39,'step35':35,'step39':39,'step47':47,'stepCut':39}[a.arm]
base=here/('fast.cpp'if simple else 'mix.cpp');t=base.read_text()
assert hashlib.sha256(t.encode()).hexdigest()==('9c5184d0fd44f693486269248746a5ff450c5652f5d91c1b1f57e483236bbd32'if simple else'be51710781da129a039bf3a83d534e11163bbbde3358267dd51c2bdbc40b6358')
def replace(x,y):
 global t
 assert t.count(x)==1,(x,t.count(x))
 t=t.replace(x,y)
def remove(x,y):
 global t
 i=t.index(x);j=t.index(y,i+len(x));t=t[:i]+t[j:]
replace('int main(int argc, char** argv) {','int main() {')
replace('std::string(argv[0]).substr(std::string(argv[0]).find_last_of("/")+1),','')
remove('inline bool high=false, refresh=false','inline bool active=false;')
replace('inline bool active=false;',f'''inline bool high=false;
inline constexpr bool refresh=true, fullvar=true, joint=true, faster=true;
inline constexpr bool shortcuts=false, precise=false, lowNoise=false;
inline constexpr bool exactPrior={"true"if is_exact else "false"};
inline bool exact=false;
inline constexpr bool fastOrder={"false" if simple else "true"}, cross_side=fastOrder;
inline constexpr bool anchors={"true"if a.arm=="stepCut"else"false"};
inline constexpr int volume={vol};
inline std::unique_ptr<ahc::truncated_order_exp> moment;
inline void initHigh(bool supported,cert::Clock::time_point stop,int q){{
    if(!supported)return;
    high=true;
    exact=exactPrior;
    ep.until=stop;ep.sites.reserve(q);
}}
inline bool active=false;''')
replace('inline bool highTiny=false;\n','')
replace('highTiny?.0001:.0005','.0005')
remove('            if(hinge::warm){','            for(int id:bucket) {w[id]=mean;')
replace('if(hinge::exact&&hinge::high_name!="inputOnly")','if(hinge::exact)')
replace('          if(hinge::scale)ahc::remove_scale(n,model->mean,model->C);\n','')
if not simple:
 if a.arm!='stepCut':remove('    if(hinge::anchors&&strict&&posterior&&p.size()>=2) {','    const int n=p.size();')
 else:t=t.replace('hinge::high_name=="broadcut"?9:5','5').replace('hinge::high_name=="broadcut"?8:4','4')
if is_exact:
 t=t.replace('namespace ahc {\n// Ascending order statistics', '// Provisional library/truncated_order_exp.hpp (expanded).\nnamespace ahc {\n// Ascending order statistics')
assert 'hinge::high_name' not in t and 'argv'not in t
a.out.write_text(t)
print(a.arm,a.out,hashlib.sha256(t.encode()).hexdigest())
