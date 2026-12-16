from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('source',type=Path);p.add_argument('output',type=Path)
p.add_argument('--area',type=int,default=60);p.add_argument('--fixed',action='store_true');p.add_argument('--ms',type=int,default=12)
p.add_argument('--base',type=int,choices=(0,1,2),default=2)
a=p.parse_args();h=Path(__file__).resolve().parent;s=a.source.read_text()
def put(x,y):
 global s
 assert s.count(x)==1,x
 s=s.replace(x,y)
put('struct Metrics{',(h/'triple68.inc').read_text()+'\nstruct Metrics{')
s=f'#define AHC068_TRIPLE_AREA {a.area}\n'+s
if a.fixed:
 s=s[:s.index('int main(){')]+'''int main(int argc,char** argv){
    assert(argc==2);ios::sync_with_stdio(false);cin.tie(nullptr);
    Problem p;p.read();ifstream in(argv[1]);Op o;vector<Op> ops;
    while(in>>o.d>>o.r>>o.c>>o.h>>o.w)ops.push_back(o);
    assert(!ops.empty());auto initial=ops.size();
    const auto stop=Clock::time_point::max();
    Plans sr(p);
    if constexpr(AHC068_COMPRESS_BASE>0){
       Fusion f(sr); f.compact_both(ops,24,stop);
    }
    int once=ops.size();
    if constexpr(AHC068_COMPRESS_BASE!=1){
       Triple68 tr(sr,stop);tr.compress(ops,stop);
       cerr<<" checked3="<<tr.tested<<" eligible3="<<tr.eligible<<" saved3="<<tr.replacements
           <<" probes3="<<tr.probes<<" confirms3="<<tr.checks<<" indexed="<<tr.seen_rects;
    }
    emit(ops);cerr<<" turns="<<ops.size()<<" initial="<<initial<<" intermediate="<<once<<'\\n';
}
'''
 s=f'#define AHC068_COMPRESS_BASE {a.base}\n'+s
else:
 put('''  int nf=0,nc=0;
  if constexpr(AHC068_FUSION){''','''  int nf=0,nc=0,nt=0,nc3=0,ne3=0,nt3=0;
  if constexpr(AHC068_FUSION){''')
 put('''     else f.compact_both(best,24,hard);
     nf=f.fused;nc=f.canceled;''','''     else f.compact_both(best,24,hard-chrono::milliseconds(AHC068_TRIPLE_MS));
     nf=f.fused;nc=f.canceled;
     if(Clock::now()<hard){
       Triple68 t(sr,hard);
       t.compress(best,hard);
       nt=t.replacements;nc3=t.probes;ne3=t.eligible;nt3=t.tested;
     }''')
 put('''<<" fused="<<nf<<" canceled="<<nc''','''<<" fused="<<nf<<" canceled="<<nc<<" saved3="<<nt<<" probes3="<<nc3<<" eligible3="<<ne3<<" windows3="<<nt3''')
 put('''chrono::milliseconds(AHC068_FUSION?30:0)''','''chrono::milliseconds(AHC068_FUSION?30+AHC068_TRIPLE_MS/3:0)''')
 s=f'#define AHC068_TRIPLE_MS {a.ms}\n'+s
a.output.write_text(s)
