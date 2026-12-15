#!/usr/bin/env python3
"""Assemble the old pinned solver and additive experiments into one file."""
import sys
from pathlib import Path
h=Path(__file__).resolve().parent
s=(h/'prior.cpp').read_text()
def change(old,new):
    global s
    assert s.count(old)==1,(old,s.count(old))
    s=s.replace(old,new)

s='#pragma GCC optimize("O3")\n'+s
change('struct Solver{',(h/'oracle.inc').read_text()+'\nstruct Solver{')
change('  string cone;', '''  string cone;
  struct Rated{Path path;int quality=INT_MIN;};
  NovelTrie trie;
  FixedOracle oracle;
  int arm=0, alt_steps=0, attempts=0, applied=0;
  uint64_t initial_hash=0;
  int calls=0, before_calls=0, before_novel=0;
  int best_seen, last_used, exhausted, max_width, discarded;
  array<int,K> shop_last{};
  bool scan=false;''')
change('  void move_to(int v,bool warm){','''  bool has_oracle() const {return scan||arm>=2;}
  void move_to(int v,bool warm){''')
change('if(stock[v].insert(cone).second)++score;','''if(stock[v].insert(cone).second){++score;if(has_oracle())trie.add(cone,v);}
      shop_last[v]=answer.size();''')
change('    queue<int> q;dist.fill(N);','    if(has_oracle())oracle.prepare(g);\n    queue<int> q;dist.fill(N);')
change('Path choose(int steps,bool frontier,Clock::time_point deadline){','Path choose(int steps,bool frontier,Clock::time_point deadline,int widen=1,bool freeze=false){')
change('const int cap=AHC060_RICH?1800:WORK, width=AHC060_RICH?104:56;', 'const int cap=(AHC060_RICH?1800:WORK)*widen, width=(AHC060_RICH?104:56)*widen;')
change('const bool can_flip=AHC060_RICH==2&&dispatch%12==0;', '''const bool can_flip=!freeze&&AHC060_RICH==2&&dispatch%12==0;
    best_seen=DEPTH+1;discarded=0;max_width=0;''')
change('      if(!stock[p.at].contains(unpack(p.word))&&s>quality){best=p;quality=s;}','''      if(!stock[p.at].contains(unpack(p.word))){
        best_seen=min(best_seen,p.cost());
        keep_option(p,s);
        if(s>quality){best=p;quality=s;}
      }''')
change('        if(next.size()>size_t(width)){','''        max_width=max(max_width,int(next.size()));
        if(next.size()>size_t(width)){
          discarded+=next.size()-width;''')
change('    probes+=used;', '''    last_used=used;exhausted=used>=cap;
    probes+=used;''')
change('    for(int i=0;i<out.length;++i)out.move[i]=route[i];','''    for(int i=0;i<out.length;++i){
      out.at=out.move[i]=route[i];if(out.at>=K)out.word=2*out.word+red[out.at];
    }''')
change('  void run(Clock::time_point cutoff){','''  bool novelty(const Path& p) const {
    return p.length<=DEPTH && p.at<K && !stock[p.at].contains(unpack(p.word));
  }
  bool same_start(const Path& p,const Path& q)const{
    return p.cost()==q.cost()&&p.flip==q.flip&&p.move==q.move;
  }
  void inspect(const Path& original,int steps,Clock::time_point cutoff,mt19937& replay){
    auto aft=random;auto ps=probes;
    const bool adaptive=dispatch%12==0;
    bool orig_novel=novelty(original);
    int fmin=best_seen,fprobes=last_used,flim=exhausted,fdrop=discarded;
    Path frozen=original;
    random=replay;
    if(adaptive){
      frozen=choose(steps,true,cutoff,1,true);
      fmin=best_seen;fprobes=last_used;flim=exhausted;fdrop=discarded;
    }
    bool frozen_novel=novelty(frozen);
    auto q=oracle.solve(prev,at,red,trie,steps,18000);
    auto r=oracle.solve(prev,at,red,trie,steps,18000,false);
    random=replay;
    auto wide=choose(steps,true,cutoff,4,true);
    int wmin=best_seen,wprobes=last_used;
    random=aft;probes=ps;
    if(q.exact&&r.exact)assert(q.len==r.len&&q.shops==r.shops);
    if(q.exact&&fmin<=steps)assert(q.len<=fmin);
    if(q.exact&&wmin<=steps)assert(q.len<=wmin);
    if(q.len<FixedOracle::BIG) {
      int u=prev,v=at;uint64_t word=1;
      for(int i=0;i<q.len;++i){
        int x=q.path[i];
        assert(x!=u&&find(g[v].begin(),g[v].end(),x)!=g[v].end());
        if(i+1<q.len)assert(x>=K),word=word*2+red[x];
        u=v;v=x;
      }
      assert(v<K&&word==q.word&&!stock[v].contains(unpack(word)));
    }
    ++calls;
    cerr<<"D,"<<dispatch<<','<<answer.size()<<','<<steps<<','<<score<<','<<adaptive<<','
        <<orig_novel<<','<<original.cost()<<','<<(original.flip>=0)<<','
        <<frozen_novel<<','<<frozen.cost()<<','<<fmin<<','<<fprobes<<','<<flim<<','<<fdrop<<','
        <<wmin<<','<<wprobes<<','<<novelty(wide)<<','
        <<q.len<<','<<q.shops<<','<<q.exact<<','<<q.checks<<','<<q.unique<<','<<q.shortcut<<','
        <<r.len<<','<<r.shops<<','<<r.exact<<','<<r.checks<<','<<r.unique<<'\\n';
  }
  void run(Clock::time_point cutoff){''')
change('      const auto p=choose(steps,AHC060_FRONTIER,cutoff);','''      for(auto& q:pool)q.quality=INT_MIN;
      const bool sample=scan&&(dispatch%9==1||dispatch%12==0);
      Path p;
      if(sample){
        auto replay=random;
        p=choose(steps,AHC060_FRONTIER,cutoff);
        inspect(p,steps,cutoff,replay);
      }else p=choose(steps,AHC060_FRONTIER,cutoff);
      patch(p,steps,cutoff);''')
change('    const int initial=score;','''    initial_hash=1469598103934665603ULL;
    for(int x:answer)initial_hash=(initial_hash^uint32_t(x))*1099511628211ULL;
    const int initial=score;
    if(extra_seed)random.seed(extra_seed);''')
change('    cerr<<"base="<<initial<<" score="<<score<<" probes="<<probes<<\'\\n\';','''    if(!quiet)cerr<<"base="<<initial<<" score="<<score<<" probes="<<probes<<" calls="<<calls
        <<" attempts="<<attempts<<" applied="<<applied<<" alt_steps="<<alt_steps
        <<" flip_arms="<<flip_arms<<" lookups="<<lookups<<" vetoes="<<vetoes<<" extra_flips="<<additional
        <<" delayed="<<delayed<<" used_look="<<used_look<<" warm_hash="<<initial_hash<<" dispatch="<<dispatch<<'\\n';''')
change('  void run(Clock::time_point cutoff){',(h/'flip.inc').read_text()+'\n  void run(Clock::time_point cutoff){')
change('  void run(Clock::time_point cutoff){','  int run(Clock::time_point cutoff,uint32_t extra_seed=0,bool quiet=false){')
change("    for(int op:answer)cout<<op<<'\\n';",'''    if(!quiet)for(int op:answer)cout<<op<<'\\n';
    return initial;''')
change('int main(){','''#ifndef UNIT_TEST
int main(int argc,char** argv){''')
change('  Solver p;p.read();p.run(cutoff);','''  Solver p;
#ifdef STUDY
  if(argc>1)p.scan=string_view(argv[1])=="scan";
  if(argc>1&&!p.scan)p.arm=atoi(argv[1]);
  uint32_t extra=argc>2?strtoul(argv[2],nullptr,10):0;
  if(p.arm==5||p.arm==6){
    // Same total wall budget and same warmup as both single runs.
    // Alternate only the post-warmup seed, keep best complete/partial output.
    int inner=p.arm==5?0:2;
    auto until=Clock::now()+chrono::milliseconds(300);
    vector<int> answer;
    int value=-1,runs=0,base=-1;
    uint32_t winner=0,seed=extra;
    uint64_t warm=0;
    while(runs==0||Clock::now()+chrono::milliseconds(7)<until){
      Solver attempt;attempt.arm=inner;
      if(runs==0)attempt.read();
      else {
        attempt.g=p.g;attempt.dist=p.dist;attempt.want=p.want;attempt.t=p.t;attempt.random=p.random;
        if(attempt.has_oracle())attempt.oracle.prepare(attempt.g);
      }
      if(runs==0){
        p.g=attempt.g;p.dist=attempt.dist;p.want=attempt.want;p.t=attempt.t;p.random=attempt.random;
      }
      int b=attempt.run(until,seed,true);
      if(runs==0)base=b,warm=attempt.initial_hash;
      else assert(b==base&&warm==attempt.initial_hash);
      if(attempt.score>value){value=attempt.score;answer.swap(attempt.answer);winner=seed;}
      ++runs;
      seed=seed*1664525u+1013904223u;
    }
    for(int op:answer)cout<<op<<'\\n';
    cerr<<"score="<<value<<" base="<<base<<" warm_hash="<<warm<<" runs="<<runs<<" extra_seed="<<winner<<'\\n';
    return 0;
  }
#else
  constexpr uint32_t extra=0;
#endif
  p.read();p.run(cutoff,extra);''')
s+='\n#endif\n'
Path(sys.argv[1]).write_text(s)
