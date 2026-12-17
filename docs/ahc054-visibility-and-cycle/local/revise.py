#!/usr/bin/env python3
from pathlib import Path
P=Path(__file__).resolve().parent
s=(P/'sight-v1.inc').read_text()
s=s.replace('int candidates=0, first=-1, lo=0, hi=0, grew=0;',
            'int candidates=0, first=-1, lo=0, hi=0, grew=0, early=0, attempts=0, bounded=0;')
s=s.replace('  Clear check,origin;','''  Clear check,origin;
  PublicBfs public_bfs;
  vector<int> actual_goal_dist,pending;
  int track_start=-1,prev_pos=-1;''')
s=s.replace('  explicit Engine(Problem& p_, vector<char> a)',(P/'horizon.inc').read_text()+'  Projection prev;\n  explicit Engine(Problem& p_, vector<char> a)')
s=s.replace('hops(z),q(z),check(z),origin(z) {seen[p.start]=1;}', 'hops(z),q(z),check(z),origin(z),public_bfs(p) {seen[p.start]=1;if(AHC054_SIGHT>=4)reset_dist();}')
s=s.replace('    free[cut]=0;','    if(cut>=0)free[cut]=0;')
start=s.index('  bool intercept(')
end=s.index('    for(int v=0;v<z;++v)avail',start)
s=s[:start]+'''  bool intercept(int pos,int L,Clock::time_point until,bool early=false,int depth=0){
    if(!early)++met.visible;
    vector<int> cuts;
    if(early){
      check.run(p,p.goal,[&](int v){return plan[v];},pos);
      for(int v=pos;v!=p.goal;v=check.par[v])if(!seen[v])cuts.push_back(v);
      // Usually more than one short old route-parity obstruction tested.
      cuts.push_back(-1);
    }else{
      const int dv=direction_step(pos,p.goal);
      assert(L>=1&&dv);
      for(int v=pos+dv;v!=p.goal;v+=dv)if(!seen[v]){assert(plan[v]&&p.empty[v]&&!wall[v]);cuts.push_back(v);}
      if(cuts.empty()){++met.no_cut;return false;}
    }
'''+s[end:]
s=s.replace('      if(d<=L)continue;\n      has_bypass=true;','      if(d>=0)has_bypass=true;\n      if(d<=L)continue;')
s=s.replace('    if(!has_bypass){++met.no_bypass;return false;}',
    '    if(!has_bypass){++met.no_bypass;return false;}')
s=s.replace('          const int cut=i%3==0?cuts.front():(i%3==1?cuts.back():cuts[rng()%cuts.size()]);',
            '          const int cut=i%3==0?cuts.front():(i%3==1?cuts.back():cuts[rng()%cuts.size()]);')
s=s.replace('    if(met.first<0)met.first=met.turns;',
            '    if(AHC054_SIGHT>=4)reset_dist();\n    if(early)++met.early;\n    if(met.first<0)met.first=met.turns;')
s=s.replace('cerr<<"CERT "<<met.turns<<\' \'<<pos<<\' \'<<L<<\' \'<<actual<<\' \';',
            'cerr<<"CERT "<<met.turns<<\' \'<<pos<<\' \'<<L<<\' \'<<actual<<\' \'<<(early?depth:0)<<\' \'<<(early&&AHC054_SIGHT>=5?track_start:-1)<<\' \';')
start=s.index('    if(!finish && AHC054_SIGHT>=2){')
end=s.index('    output_action(p,e.to_plant',start)
s=s[:start]+'''    if(!finish && AHC054_SIGHT>=2){
      if(e.seen[p.goal])finish=true;
      else if(int L=e.goal_ray(pos,e.plan);L>0){
        const auto until=min(cutoff,Clock::now()+chrono::milliseconds(62));
        if(!e.intercept(pos,L,until))finish=true;
      }else if(AHC054_SIGHT>=4 && e.actual_goal_dist[pos]<=45){
        if(AHC054_SIGHT>=5)e.update_from_previous(pos);
        const int H=AHC054_SIGHT>=5?19:1;
        bool consider=AHC054_SIGHT>=5;
        if(!consider)for(int v:p.adj[pos])if(e.plan[v]&&e.goal_ray(v,e.plan))consider=true;
        if(consider){
          ++e.met.attempts;
          int nodes=AHC054_SIGHT>=5?54:8;
          const auto bound_time=min(cutoff,Clock::now()+chrono::milliseconds(4));
          int U=e.horizon(pos,e.seen,e.pending,H,nodes,bound_time);
          if(U<INF){
            ++e.met.bounded;
            const auto until=min(cutoff,Clock::now()+chrono::milliseconds(62));
            e.intercept(pos,U,until,true,H);
          }
        }
      }
    }
    if(AHC054_SIGHT>=5&&!finish)e.remember(pos);
'''+s[end:]
# Track source available at every step, including if a direct-ray switch occurs.
s=s.replace('    if(!finish && AHC054_SIGHT>=2){',
            '    if(AHC054_SIGHT>=5&&!finish)e.update_from_previous(pos);\n    if(!finish && AHC054_SIGHT>=2){')
s=s.replace('        if(AHC054_SIGHT>=5)e.update_from_previous(pos);\n','')
s=s.replace("<<m.lo<<' '<<m.hi<<' '<<m.grew<<'\\n';",
            "<<m.lo<<' '<<m.hi<<' '<<m.grew<<' '<<m.early<<' '<<m.attempts<<' '<<m.bounded<<'\\n';")
(P/'sight.inc').write_text(s)
