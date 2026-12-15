from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'incumbent.cpp').read_text()
s=s.replace('#define AHC054_PLAN_MS 760','#define AHC054_PLAN_MS 1050').replace('#define AHC054_WORK 28','#define AHC054_WORK 40')
def sub(a,b):
 global s
 assert s.count(a)==1,a[:80]
 s=s.replace(a,b)
sub('struct Fictional {',"""#ifndef AHC054_FAST_REPLAY
#define AHC054_FAST_REPLAY 1
#endif
#ifndef AHC054_REPLAY_STATS
#define AHC054_REPLAY_STATS 0
#endif
struct Fictional {""")
sub('  char known[CAP],open[CAP];','  char known[CAP],open[CAP],ray_done[CAP];\n  long long visits=0,ray_visits=0;')
sub('  void from(int dest) {','  void from(int dest,int source=-1) {')
sub('      int v=q[i],d=dist[v]+1;\n#define AHC054_FIC','      int v=q[i],d=dist[v]+1;\n      if(v==source)break;\n      if constexpr(AHC054_REPLAY_STATS)++visits;\n#define AHC054_FIC')
sub('Checkpoint* snapshot=nullptr,int at_step=-1) {','Checkpoint* snapshot=nullptr,int at_step=-1,bool fast=AHC054_FAST_REPLAY,MotionTrace* trace=nullptr,int cursor=0) {')
sub('    known[start]=1;\n    int pos=start,target=-1,at=0;','    known[start]=1;\n    if(fast)fill_n(ray_done,area,0);\n    int pos=start,target=-1,at=0;')
sub('      if(target>=0)from(target);','      if(target>=0)from(target,fast?pos:-1);')
sub('      for(int dv:delta)for(int u=pos+dv;known[u]!=3;u+=dv) {\n        if(open[u])known[u]=1;\n        else {if(known[u]!=2){changed=true;known[u]=2;blocked[u]=-2;}break;}\n      }',
"""      if(!fast||!ray_done[pos]){
        ray_done[pos]=1;
        for(int dv:delta)for(int u=pos+dv;known[u]!=3;u+=dv) {
          if constexpr(AHC054_REPLAY_STATS)++ray_visits;
          if(open[u])known[u]=1;
          else {if(known[u]!=2){changed=true;known[u]=2;blocked[u]=-2;}break;}
        }
      }""")
sub('        if(changed||target!=goal){target=goal;from(target);}','        if(changed||target!=goal){target=goal;from(target,fast?pos:-1);}')
sub('        if(changed&&target>=0)from(target);','        if(changed&&target>=0&&(!fast||!known[target]))from(target,fast?pos:-1);')
sub('          target=pad[order[at++]];from(target);','          target=pad[order[at++]];from(target,fast?pos:-1);')
sub('  vector<vector<int>> order(16,vector<int>(z));',"""
#ifndef AHC054_ANTITHETIC
#define AHC054_ANTITHETIC 0
#endif
  vector<vector<int>> order(AHC054_TAPES,vector<int>(z));""")
sub('  for(auto& tape:order){iota(tape.begin(),tape.end(),0);tape.erase(tape.begin()+p.start);shuffle(tape.begin(),tape.end(),rng);}',
"""  for(int i=0;i<int(order.size());++i){
    auto&tape=order[i];
    if constexpr(AHC054_ANTITHETIC)if(i%2){tape=order[i-1];reverse(tape.begin(),tape.end());continue;}
    iota(tape.begin(),tape.end(),0);tape.erase(tape.begin()+p.start);shuffle(tape.begin(),tape.end(),rng);
  }""")
sub('      if(finish(16))win=order_index.front();',
    '      if(finish(16)){win=order_index.front();if(confirms>16&&finish(confirms))win=order_index.front();}')
sub('  struct Checkpoint {int turn=', '  struct MotionTrace {vector<int> seen_at,position,target,cursor;};\n  struct Checkpoint {int turn=')
sub('    int pos=start,target=-1,at=0;',"""    int pos=start,target=-1,at=cursor;
    if(trace){trace->seen_at.assign(area,INT_MAX);trace->seen_at[start]=-1;}""")
sub('      bool changed=false;\n      if(!fast||!ray_done[pos]){',"""      bool changed=false;
      if(trace){trace->position.push_back(pos);trace->target.push_back(target);trace->cursor.push_back(at);}
      if(!fast||!ray_done[pos]){""")
sub('          if constexpr(AHC054_REPLAY_STATS)++ray_visits;','''          if constexpr(AHC054_REPLAY_STATS)++ray_visits;
          if(trace&&trace->seen_at[u]==INT_MAX)trace->seen_at[u]=step;''')
sub('namespace online54 {',(p/'maturity.inc').read_text()+'\n'+(p/'guard.inc').read_text()+'\n'+(p/'multi_guard.inc').read_text()+'\nnamespace online54 {')
sub('namespace fold54 {',(p/'splice.inc').read_text()+'\n'+(p/'residual.inc').read_text()+'\n#ifndef AHC054_TAPES\n#define AHC054_TAPES 24\n#endif\nnamespace fold54 {')
sub('const vector<vector<int>>* alternate=nullptr) {','const vector<vector<int>>* alternate=nullptr,\n                           const vector<splice54::Family>* sp=nullptr,int cap=AHC054_WORK,int confirms=AHC054_TAPES) {')
sub('const int style_max=2*AHC054_WORK;','const int style_max=2*cap;')
sub('all.size()<size_t(AHC054_WORK);','all.size()<size_t(cap);')
sub('  int kinds_added=0;','  int kinds_added=0,splice_used=0;')
sub('    int kind=0,total_pair=0,detour=0;','''    int kind=0,total_pair=0,detour=0;
    if(sp&&!sp->empty()&&(AHC054_LAYER?all.size()>=28&&s%4!=3:s%4==2)&&splice_used<int(sp->size())){
      const auto& pick=(*sp)[splice_used++];
      fill(board.begin(),board.end(),0);
      for(int v:pick.q)board[v]=1;
      fill_board(p,pick.q,board,s+1,s%3!=0);
      if(put(move(board),s+1,7+pick.type,pick.q.size(),pick.d,int(pick.q.size())-1))++splice54::st.used;
      continue;
    }''')
sub('      all[i].rank=sum/count;', '''      double val=sum/count;
      if constexpr(AHC054_RISK!=0){
        if(count>3){
          auto a=all[i].scores;
          sort(a.begin(),a.begin()+count);
          int k=max(1,count/5);
          double low=accumulate(a.begin(),a.begin()+k,0.0)/k;
          if(AHC054_RISK==1)val=0.89*val+0.11*low;
          if(AHC054_RISK==2)val=0.80*val+0.20*low;
        }
      }
      all[i].rank=val;''')
sub('  const auto& e=all[win];',"""  if constexpr(AHC054_SPLICE_CONFIRM>0){
    if(all[win].kind>=7){
      const int w=all[win].scores.size();
      int prior=-1;
      double value=-1;
      for(int k:all_fin)if(all[k].kind<7){
        auto &a=all[k];int n=min(w,int(a.scores.size()));
        const double r=accumulate(a.scores.begin(),a.scores.begin()+n,0.0)/n;
        if(r>value)value=r,prior=k;
      }
      if(prior>=0&&eval(all[prior],w)){
        double sum=0,ss=0;
        for(int i=0;i<w;++i){
          double d=all[win].scores[i]-all[prior].scores[i];sum+=d;ss+=d*d;
        }
        // Same artificial tape on both boards. Require some paired evidence
        // before evicting the best ordinary legal board.
        const double mean=sum/w;
        const double sd=w>1?sqrt(max(0.0,(ss-w*mean*mean)/(w-1))):0;
        constexpr double gamma=AHC054_SPLICE_CONFIRM==1?0.36:0.65;
        if(mean<gamma*sd/sqrt(double(w)))win=prior;
      }
    }
  }
  const auto& e=all[win];""")
sub('  met.selected=e.kind;met.length=e.len;met.detour=e.detour;','  met.selected=e.kind;met.length=e.len;met.detour=e.detour;\n  splice54::st.chosen=e.kind;splice54::st.score=int(e.rank);')
sub('  const auto spine=flat_trail(p,begin+chrono::milliseconds(280),30,AHC054_MULTI?&alternate:nullptr);',
'''  const int construction_ms=AHC054_EPOCHS>=38?360:280;
  const auto spine=flat_trail(p,begin+chrono::milliseconds(construction_ms),AHC054_EPOCHS,AHC054_MULTI?&alternate:nullptr);''')
sub('  const auto static_board=fold54::choose(p,spine,base,plan_end,meta,&bank,AHC054_MULTI?&alternate:nullptr);',
'''  vector<char> escrow;
  if constexpr(AHC054_GUARD>0){
    fold54::Report previous;
    escrow=fold54::choose(p,spine,base,min(plan_end-chrono::milliseconds(410),Clock::now()+chrono::milliseconds(375)),
       previous,nullptr,AHC054_MULTI?&alternate:nullptr,nullptr,28,16);
  }
  const auto candid_end=plan_end-chrono::milliseconds(AHC054_GUARD?(AHC054_MULTI_GUARD?AHC054_GUARD_MS:145):0);
  vector<splice54::Family> sp;
  const auto split_end=min(candid_end-chrono::milliseconds(220),Clock::now()+chrono::milliseconds(AHC054_TIME_SPLICE));
  if constexpr(AHC054_SPLICE==1||AHC054_SPLICE>=3)
      sp=splice54::combine(p,spine,alternate,split_end);
  if constexpr(AHC054_SPLICE>=2){
      auto r=residual54::find_paths(p,spine,alternate,split_end);
      if constexpr(AHC054_SPLICE==2)sp=move(r);
      else {
          vector<splice54::Family> alt;
          for(int i=0;i<int(max(sp.size(),r.size()));++i){
              if(i<int(sp.size()))alt.push_back(move(sp[i]));
              if(i<int(r.size()))alt.push_back(move(r[i]));
          }
          sp=move(alt);
      }
  }
  auto static_board=fold54::choose(p,spine,base,candid_end-chrono::milliseconds(AHC054_MATURE?AHC054_MATURE_MS:0),meta,&bank,AHC054_MULTI?&alternate:nullptr,&sp);
  if constexpr(AHC054_MATURE>0)
     if(!bank.empty()){
       static_board=mature54::improve(p,static_board,candid_end,AHC054_MATURE==1);
       bank.front()=static_board;
     }''')
sub('  if(bank.empty())bank.push_back(static_board);',"""  if constexpr(AHC054_GUARD>0){
       if constexpr(AHC054_MULTI_GUARD)static_board=multiguard54::elect(p,escrow,static_board,bank,plan_end);
       else static_board=guard54::elect(p,escrow,static_board,plan_end);
       if(!bank.empty())bank.front()=static_board;
       if(guard54::st.fallback){splice54::st.chosen=10+guard54::st.fallback;}
  }
  if(bank.empty())bank.push_back(static_board);""")
sub('  assert(bank.front()==static_board);','''  assert(bank.front()==static_board);
  if constexpr(AHC054_SPLICE_STATS){
    const auto q=splice54::st;
    cerr<<"Z "<<q.spans<<' '<<q.valid<<' '<<q.created<<' '<<q.extra<<' '<<q.used<<' '
       <<q.chosen<<' '<<q.score<<' '<<q.early<<' '<<q.late<<' '<<q.stand<<'\\n';
  }''')
(p/'candidate.cpp').write_text(s)
