"""Generate strong old high-Q controls; no low-Q or 2-bag change."""
import argparse,hashlib
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('--src',type=Path,default=Path('solver.cpp'))
p.add_argument('--out',type=Path,default=Path('extra-research/high/control.cpp'))
p.add_argument('--fixed',choices=['cw55','cp55','cp48','cp42','cp35','cdepth','same'])
a=p.parse_args();t=a.src.read_text();assert hashlib.sha256(t.encode()).hexdigest()=='62e1af6fa41a0b9771226fefd7b4944bba785dfb5099e3c19ef9d76f7d16e318'
def rep(x,y):
 global t
 assert t.count(x)==1,(x,t.count(x));t=t.replace(x,y)
if a.fixed:
 config='''namespace variationHigh {
inline constexpr int width='''+str(35 if not a.fixed[-2:].isdigit()else int(a.fixed[-2:]))+''';
inline constexpr bool pair4='''+str(a.fixed.startswith('cp')).lower()+''', depth='''+str(a.fixed=='cdepth').lower()+''';
}
'''
else:
 config='''namespace variationHigh {
int width=35;bool pair4=false,depth=false;
}
'''
 rep('int main() {','int main(int argc, char** argv) {')
 rep('    const bool low=q<10*n;','''    const bool low=q<10*n;
    if(!low&&d>=3){
       std::string a=std::filesystem::path(argv[0]).filename();
       variationHigh::pair4=a.starts_with("cp");variationHigh::depth=a=="cdepth";
       if(a.starts_with("cp")||a.starts_with("cw"))variationHigh::width=std::stoi(a.substr(2));
       assert(variationHigh::width>=35&&variationHigh::width<=55);
    }''')
rep('namespace shared25 {',config+'namespace shared25 {')
rep('const int limit=rich?35:22;','const int limit=rich?variationHigh::width:22;')
rep('const int k=min<int>(40,tmp.size());','const int k=min<int>(variationHigh::width+5,tmp.size());')
assert t.count('if constexpr(H25_PAIR>0)')==2
t=t.replace('if constexpr(H25_PAIR>0)','if(variationHigh::pair4)')
rep('if constexpr(H25_PAIR==4)','if(variationHigh::pair4)')
rep('const int breadth=H25_PAIR>=2?18:8;','const int breadth=18;')
rep('auto [j,side]=H25_LOOK&&p.size()>=4&&step+1<H25_DIRECT_LIMIT&&scale.queries>=2?', '''auto [j,side]=variationHigh::depth&&it%4==0&&p.size()>=4&&step+1<H25_DIRECT_LIMIT&&scale.queries>=2?''')
a.out.write_text(t);print(a.out,hashlib.sha256(t.encode()).hexdigest())
