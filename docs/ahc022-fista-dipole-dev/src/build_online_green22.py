from pathlib import Path
import sys
HOOK=r'''
#if AHC022_DIP_MODE
    if(shape&&s>=100){
      const auto begin=Clock::now();
#if defined(AHC022_DIP_DUMP) && defined(AHC022_DIP_FIXED)
      const auto stop=Clock::time_point::max();
#else
      const auto stop=std::min(deadline-std::chrono::milliseconds(1775),begin+std::chrono::milliseconds(AHC022_DIP_MS));
#endif
      auto x=dipole22::choose(l,s,delta,temp,fixed,location,exit,offsets,stop);
#ifdef AHC022_DIP_TRACE
      std::cerr<<"DIP "<<x.status<<' '<<x.edges<<' '<<x.guards<<' '<<x.oldE<<' '<<x.field.e<<' '<<x.scaled.e
          <<' '<<x.minratio<<' '<<x.debt_ratio<<' '
          <<std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-begin).count()<<'\n';
#endif
      if(x.status==4){
        auto& v=AHC022_DIP_MODE==2?x.scaled:x.field;
        if constexpr(AHC022_DIP_MODE==3){
          Levels shadow;shadow.build(delta,s,true,&v.palette);
          const volatile double same_work=shadow.distance[0][shadow.k-1];(void)same_work;
        }else{
          temp=std::move(v.t);
          levels.build(delta,s,true,&v.palette);
        }
      }
    }
#endif
#ifdef AHC022_DIP_DUMP
    std::cout<<l<<' '<<n<<' '<<s<<' '<<delta<<' '<<d<<'\n';
    for(auto [y,x]:offsets)std::cout<<y<<' '<<x<<'\n';
    placement();
    std::exit(0);
#endif
'''
s=Path(sys.argv[1]).read_text()
source=Path(sys.argv[2]).read_text()
def one(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b,1)
one('  static constexpr int K=9;','  static constexpr int K=17;')
one('  void build(int delta,int s,bool multilevel){\n    k=multilevel?9:2;',
    '  void build(int delta,int s,bool multilevel,const std::vector<int>* values=nullptr){\n'
    '    k=values?values->size():(multilevel?9:2);\n    assert(1<=k&&k<=K);')
one('      t[a]=500+lround(delta*(2.0*a/(k-1)-1));',
    '      t[a]=values?(*values)[a]:(500+lround(delta*(2.0*a/(k-1)-1)));')
one('struct Puzzle {',source+'\nstruct Puzzle {')
one('    long long denominator=100000;',HOOK+'    long long denominator=100000;')
one('            for(int u=0;u<levels.k;++u)for(int v=0;v<u;++v)\n'
    '              info+=weight[u]*weight[v]*levels.distance[u][v];',
    '            int active[Levels::K],nonzero=0;\n'
    '            for(int u=0;u<levels.k;++u)if(weight[u]>0)active[nonzero++]=u;\n'
    '            for(int x=0;x<nonzero;++x)for(int y=0;y<x;++y){\n'
    '              const int u=active[x],v=active[y];\n'
    '              info+=weight[u]*weight[v]*levels.distance[u][v];\n'
    '            }')
print(s,end='')
