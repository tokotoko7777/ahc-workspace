from pathlib import Path
import hashlib,sys
here=Path(__file__).parent
src=(here/'parents/incumbent.cpp').read_bytes()
assert hashlib.sha256(src).hexdigest()=='04700d76a901b392fb29d2d5f01a58d388975c67614b3fbceb315ca1adfaf412'
code=src.decode()
tr=r'''
#ifdef TAIL_SHADOW_TRACE
namespace tail_trace {
void snap(const char* at,const Balancer& b,const Moments& m,const Scale& s){
  std::cout<<"#snap "<<at<<' '<<s.queries;
  for(int a:b.where)std::cout<<' '<<a;
  auto prec=std::cout.precision(17);
  for(int i=0;i<b.n;++i)std::cout<<' '<<std::max(.0001,m.mean[i]);
  std::cout.precision(prec);
  std::cout<<'\n';
}
}
#endif
'''
code=code.replace('struct GroupOrder {', '''} // forest025
'''+tr+'''
namespace forest025 {
struct GroupOrder {''')
s='''    for(int iteration=0;iteration<maxround&&Clock::now()<stop;++iteration){\n        if(scale.queries<=0)break;'''
r='''#ifdef TAIL_SHADOW_TRACE
    const int budgetAtStart=scale.queries;
    bool p20=false,p08=false;
    tail_trace::snap("start",b,model,scale);
#endif
    for(int iteration=0;iteration<maxround&&Clock::now()<stop;++iteration){
#ifdef TAIL_SHADOW_TRACE
        if(!p20&&scale.queries<=std::max(1,budgetAtStart/5)){
            tail_trace::snap("tail20",b,model,scale);p20=true;
        }
        if(!p08&&scale.queries<=std::max(1,budgetAtStart/12)){
            tail_trace::snap("tail08",b,model,scale);p08=true;
        }
#endif
        if(scale.queries<=0)break;'''
assert code.count(s)==1;code=code.replace(s,r)
s='''    cert::stats.used=cert::stats.remaining-scale.queries;'''
r='''#ifdef TAIL_SHADOW_TRACE
    if(low)tail_trace::snap("terminal",b,*calibrated,scale);
#endif
    cert::stats.used=cert::stats.remaining-scale.queries;'''
assert code.count(s)==1;code=code.replace(s,r)
Path(sys.argv[1]).write_text('#define TAIL_SHADOW_TRACE 1\n'+code)
