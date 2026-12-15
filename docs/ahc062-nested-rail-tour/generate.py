#!/usr/bin/env python3
import sys
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'prior.cpp').read_text()
def replace(a,b):
 global s
 assert s.count(a)==1,a
 s=s.replace(a,b)
s='#pragma GCC optimize("O3")\n'+s
replace('public:\n  template<class Weights>', 'public:\n'+(p/'treap.inc').read_text()+'\n  template<class Weights>')
replace('  void solve(Clock::time_point deadline){',(p/'stations.inc').read_text()+(p/'buffer.inc').read_text()+(p/'three.inc').read_text()+'''\n  void solve(Clock::time_point deadline,int mode,int width,int budget){''')
replace('    WeightedSequenceTreap route(p,w);','''    const auto base=initial;
    long long built_best=0;
    if(mode>=2&&mode!=104){
      const auto build_deadline=min(deadline,Clock::now()+chrono::milliseconds(budget));
      vector<pair<int,int>> options;
      if(mode==100)options={{4,0},{5,0},{101,0},{101,4},{5,4},{4,4},{5,1},{5,5}};
      else if(mode==102||mode==103)options={{5,0},{5,4},{5,2}};
      else if(mode==106||mode==107)options={{6,0},{6,4},{5,2}};
      else if(mode==101)for(int f=0;f<8;++f)options.emplace_back(101,f);
      else for(int f=0;f<(mode<=5?8:1);++f)options.emplace_back(mode,f);
      for(auto [L,f]:options){
        if(Clock::now()>=build_deadline)break;
        auto [v2,z]=L==101?buffer_path(f,0,build_deadline):station_path(L,f,width,build_deadline);
        built_best=max(built_best,v2);
        if(v2>initial){initial=v2;p=move(z);chosen_lanes=L;chosen_flags=f;}
      }
    }
    WeightedSequenceTreap route(p,w);''')
replace('    constexpr int max_trials=280000;','    const int max_trials=(mode==0||mode==104)?280000:INT_MAX;')
replace('      if(AHC062_ROTATE&&seed%8==0){','''      if((mode==103||mode==107)&&seed%5==0){
        accepted+=redirect(route,gen()%v,seed>>7);
        continue;
      }
      if(AHC062_ROTATE&&seed%8==0){''')
replace('route.try_reverse(l,r,[](long long d){return d>0;})','(mode==0 ? route.try_reverse(l,r,[](long long d){return d>0;}) : route.reverse_positive(l,r))')
replace('    cerr<<"init="','''    cerr<<"base="<<base<<" lanes="<<chosen_lanes<<" flags="<<chosen_flags<<" built="<<built_best<<" states="<<build_nodes<<" trials3="<<proposals3<<" moves3="<<taken3<<' ';
    cerr<<"init="''')
replace('int main(){','''#ifndef AHC062_TEST
int main(int argc,char** argv){''')
replace('  const auto deadline=Clock::now()+chrono::milliseconds(2350);','''  const auto start=Clock::now();
  int mode=103,width=32,total=2350,budget=1200;
#ifdef STUDY
  if(argc>1)mode=atoi(argv[1]);
  if(argc>2)width=atoi(argv[2]);
  if(argc>3)total=atoi(argv[3]);
  if(argc>4)budget=atoi(argv[4]);
#endif
  const auto deadline=start+chrono::milliseconds(total);''')
replace('p.solve(deadline);','p.solve(deadline,mode,width,budget);')
s+='\n#endif\n'
Path(sys.argv[1]).write_text(s)
