"""Add a dual terminal-twig move to the frozen, bundled AHC020 incumbent."""
from pathlib import Path
import sys
base,fast,inc,dest=map(Path,sys.argv[1:])
s=base.read_text()
# Quoted marker unique even if bundled DSU adds other include directives.
assert s.count("#include <bits/stdc++.h>")==1
s=s.replace("#include <bits/stdc++.h>",'#pragma GCC optimize("O3")\n#include <bits/stdc++.h>',1)
s=s.replace("#define AHC020_JOINT 0","#define AHC020_JOINT 1",1)
assert s.count("vector<int> steiner(")==1
s=s.replace("vector<int> steiner(","vector<int> legacy_steiner(",1)
assert s.count("struct TerminalKey {")==1
s=s.replace("struct TerminalKey {",fast.read_text()+"\nstruct TerminalKey {",1)
a=s.index("    vector<int> fallback;\n    Int base=in.mst(p,scratch,&fallback);")
b=s.index("    cost.emplace(key,value);",a)
s=s[:a]+"""    Int base=in.mst(p,scratch);
    Int value=fast_wire(in,p,base,nullptr);
"""+s[b:]
mark="void print(ostream& out,const vector<int>& a){"
assert s.count(mark)==1
s=s.replace(mark,inc.read_text()+"\n"+mark,1)
end=s.index("#ifndef AHC020_NO_MAIN\nint main(){")
s=s[:end]+r'''#ifndef AHC020_ARM
#define AHC020_ARM 2
#endif
#ifndef AHC020_NO_MAIN
int main(){
  const auto start=Clock::now();
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  Instance in{};
  in.initialize();
  in.shortest_paths();
  JointCost net{in};
  net.cost.reserve(16384);
  vector<unsigned char> scratch;
  int sa=0,la=0,sj=0,lj=0;
  auto p0=find_power(in,start+chrono::milliseconds(400),
                     [&](const auto& p){return in.mst(p,scratch);},sa,la);
  auto p1=find_power(in,start+chrono::milliseconds(850),
                     [&](const auto& p){return net(p);},sj,lj);
  WorkStats stats;
  stats.warm_mst=radio_cost(p0)+net(p0);
  stats.warm_joint=radio_cost(p1)+net(p1);
  vector<int> power=stats.warm_mst<stats.warm_joint?p0:p1;
  stats.warm=min(stats.warm_mst,stats.warm_joint);
  stats.warm_hash=warm_fingerprint(power);
  stats.warm_ms=chrono::duration_cast<chrono::milliseconds>(Clock::now()-start).count();
  if constexpr(AHC020_ARM!=0)
    power=extend<AHC020_ARM>(in,power,net,start+chrono::milliseconds(1740),stats);
  auto wire=exact_wire(in,power);
  Int cc=wire_cost(in,wire),rr=radio_cost(power);
  assert(cc+rr<=stats.warm);
#ifdef AHC020_STATS
  cerr<<stats.warm_hash<<' '<<stats.warm<<' '<<stats.warm_mst<<' '<<stats.warm_joint<<' '
      <<stats.warm_ms<<' '<<sa<<' '<<sj<<' '<<stats.extra_steps<<' '<<stats.single_tries<<' '<<stats.single_legal<<' '
      <<stats.single_best<<' '<<stats.twig_tries<<' '<<stats.twig_pairs<<' '<<stats.twig_legal<<' '
      <<stats.twig_accepted<<' '<<stats.twig_best<<' '<<stats.both_only<<' '<<stats.frontiers<<' '
      <<stats.frontier_options<<' '<<stats.twig_cost_queries<<' '<<stats.twig_two_receivers<<' '
      <<stats.twig_delta<<' '<<stats.twig_delta_wire<<' '<<stats.twig_delta_power<<' '<<net.misses<<' '
      <<rr<<' '<<cc<<'\n';
#endif
  print(cout,power);
  print(cout,wire);
}
#endif
'''
dest.write_text(s)
