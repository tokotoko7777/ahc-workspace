"""Embed calibrated power policy in bundled own AHC018 code (no external include)."""
import argparse
from pathlib import Path

p=argparse.ArgumentParser(description=__doc__)
for n in ("archive","policy","quantiles","output"):
    p.add_argument(n,type=Path)
args=p.parse_args()
s=args.archive.read_text()
def inject(old,new):
    global s
    assert s.count(old)==1,old
    s=s.replace(old,new,1)

inject("#include <bits/stdc++.h>",'#pragma GCC optimize("O3")\n#include <bits/stdc++.h>')
inject("#define AHC018_ROUTE_PROBES 0","#define AHC018_ROUTE_PROBES 1")
inject("namespace {\nusing Clock", "namespace {\n"+args.quantiles.read_text()
       +"\n"+args.policy.read_text()+"\nusing Clock")
inject("  vector<char> hole,wet;", """  vector<char> hole,wet;
  vector<conditional_power::Bracket> bound;
  conditional_power::Optimizer planner;""")
inject("    hole.assign(n*n,0);", """    bound.resize(n*n);
    hole.assign(n*n,0);""")
inject("  void drill(int p,int prediction) {", """  conditional_power::Feature local_feature(int p) const {
    return conditional_power::feature(bound,p,[&](int s,int length,int d){
      int y=s/n+length*Ys[d],x=s%n+length*Xs[d];
      return (0<=y&&y<n&&0<=x&&x<n)?y*n+x:-1;
    });
  }

  void drill(int p,int prediction) {""")
inject("""    int total=partial[p];
    while(!ended){
      const int power=Clock::now()>=stop?5000:total==0?first:next;""", """    int total=partial[p];
    auto f=local_feature(p);
    bool optimize=Clock::now()<stop;
    if(optimize){
      planner.fit(c,f,total);
#ifdef AHC018_POWER_DIAGNOSTIC
      cout<<"# power-feature "<<p<<' '<<total<<' '<<f.kind<<' '<<f.band<<' '
          <<f.center<<' '<<f.scale<<'\\n';
#endif
    }
    while(!ended){
      const int power=Clock::now()>=stop?5000:optimize?planner.next[total]-total:total==0?first:next;""")
inject("""        hole[p]=1;
        hardness[p]=clamp(total-power/2,10,5000);""", """        hole[p]=1;
        bound[p]={max(10,total-power+1),min(5000,total)};
        // Preserve the legacy value used by its path field; only power decisions use bound.
        hardness[p]=clamp(total-power/2,10,5000);""")
inject("""      hole[p]=1;
      hardness[p]=max(10,power/2);""", """      hole[p]=1;
      bound[p]={10,power};
      hardness[p]=max(10,power/2);""")
inject("#ifndef AHC018_NO_MAIN\nint main(){", """#ifdef AHC018_POWER_OFFLINE
// Offline replay only. Normal solver never sees true hardness.
int main(){
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  conditional_power::Optimizer opt;
  int c,paid,kind,band,center,scale,h;
  while(cin>>c>>paid>>kind>>band>>center>>scale>>h){
    opt.fit(c,{kind,band,center,scale},paid);
    const int start=paid;
    int commands=0;
    while(paid<h){
      const int next=opt.next[paid];
      assert(next>paid&&next<=conditional_power::HMAX);
      paid=next; ++commands;
    }
    cout<<commands*c+paid-start<<' '<<commands<<' '<<paid<<'\\n';
  }
}
#elif !defined(AHC018_NO_MAIN)
int main(){""")
args.output.write_text(s)
