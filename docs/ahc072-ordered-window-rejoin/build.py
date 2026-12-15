#!/usr/bin/env python3
from pathlib import Path
import argparse,json,re
p=Path(__file__).resolve().parent
s=(p/'incumbent.cpp').read_text()
def r(a,b):
 global s
 assert s.count(a)==1,a
 s=s.replace(a,b)
r('#define BUDGET_MS 760', '#define BUDGET_MS 1100')
r('namespace {\nusing Clock=', '''#ifndef WINDOW_CACHE
#define WINDOW_CACHE 0
#endif
#ifndef STAGE_MIX
#define STAGE_MIX 0
#endif
#ifndef TREE_MODE
#define TREE_MODE 0
#endif
#ifndef SINGLE_BRIDGE
#define SINGLE_BRIDGE 0
#endif
#ifndef BRANCH_PATCH
#define BRANCH_PATCH 0
#endif
#ifndef PATCH_FRONT_PCT
#define PATCH_FRONT_PCT 74
#endif
#ifndef PATCH_NEUTRAL
#define PATCH_NEUTRAL 0
#endif
#ifndef PATCH_SPEED
#define PATCH_SPEED 0
#endif
#ifndef PATCH_MODE
#define PATCH_MODE 0
#endif
#ifndef CONSTRUCT
#define CONSTRUCT 0
#endif
#ifndef CARGO_BEAM
#define CARGO_BEAM 0
#endif
#ifndef SCHEDULE_MODE
#define SCHEDULE_MODE 0
#endif
#ifndef FRONT_REPEAT
#define FRONT_REPEAT 0
#endif
namespace {
using Clock=''')
r('  int mix_windows=0,', '''  int tree_trials=0,tree_relaxed=0,tree_legal=0,tree_gain=0;
  int single_trials=0,single_accept=0,single_saved=0;
  int join_nodes=0,join_shared=0,join_gain=0;
  int forest_solved=0,forest_best=100000,forest_prefix=0,forest_left=0;
  int cargo_trials=0,cargo_kept=0,cargo_states=0,cargo_gain=0;
  int bfs_hit=0,bfs_miss=0,stage_trials=0,stage_accept=0,stage_gain=0,stage_completions=0;
  int schedule_trials=0,schedule_rebuild=0,schedule_accept=0,schedule_gain=0,schedule_routegain=0,schedule_maxspan=0;
  int patch_attempts=0,patch_gains=0,patch_accept=0,patch_states=0,patch_rstates=0,patch_reverse=0,patch_alt_exit=0,patch_duplicate=0,patch_neutral=0;
  int mix_windows=0,''')
r('  struct MixedResult{',''+(p/'routes/memo.inc').read_text()+'  struct MixedResult{')
r('Clock::time_point stop,bool shortcut=MIX_FAST)const{','Clock::time_point stop,bool shortcut=MIX_FAST,WindowMemo* memo=nullptr)const{')
r('auto g=ground;g[at]=-1;\n    struct Item', 'auto g=ground;g[at]=-1;\n    unsigned removed=memo?memo->bit(at):0;\n    struct Item')
r('       const auto reach=parity_search(at,u,ha,hb,n,g,required);','''       const auto make=[&](){return parity_search(at,u,ha,hb,n,g,required);};
       optional<ParityReach> local;
       const auto& reach=memo?memo->reach(at,u,n,required,removed,make):local.emplace(make());''')
r('       ++cnt[k];++n;at=u;g[u]=-1;','       ++cnt[k];++n;at=u;g[u]=-1;if(memo)removed|=memo->bit(at);')
r('    const auto a=home_back(ha,g),b=home_back(hb,g);\n    const auto r=parity_search(at,-1,ha,hb,n,g);','''    optional<Sheet> taken_a,taken_b;
    const auto mka=[&](){return home_back(ha,g);}, mkb=[&](){return home_back(hb,g);};
    const auto& a=memo?memo->back(ha,removed,mka):taken_a.emplace(mka());
    const auto& b=memo?memo->back(hb,removed,mkb):taken_b.emplace(mkb());
    optional<ParityReach> taken_r;
    const auto mkr=[&](){return parity_search(at,-1,ha,hb,n,g);};
    const auto& r=memo?memo->reach(at,-1,n,-2,removed,mkr):taken_r.emplace(mkr());'''.replace('}, mkb','}; const auto mkb'))
r('Clock::time_point stop)const{\n    const int m=place.size()', 'Clock::time_point stop, WindowMemo* memo=nullptr)const{\n    const int m=place.size()')
r('auto x=mixed_order(route,ground,ca,cb,true,stop);','auto x=mixed_order(route,ground,ca,cb,true,stop,MIX_FAST,memo);')
r('Stats& st,bool shortcut=MIX_FAST)const{', 'Stats& st,bool shortcut=MIX_FAST,bool cache=WINDOW_CACHE,bool stage=STAGE_MIX)const{')
r('          if(!okay)continue;\n          for(int v=', '''          if(!okay)continue;
          optional<WindowMemo> memo;
          if(cache) memo.emplace(all,st);
          for(int v=''')
r('exact_pickup_order(all,start,ca,cb,old-remainder-best.gain,end)','exact_pickup_order(all,start,ca,cb,old-remainder-best.gain,end, memo?&*memo:nullptr)')
r('mixed_order(ord,start,ca,cb,mode>=2,end,shortcut);','mixed_order(ord,start,ca,cb,mode>=2,end,shortcut,memo?&*memo:nullptr);')
r('            st.mix_gain+=gain;', '''            if(decision.partial==2){++st.stage_accept;st.stage_gain+=gain;}
            if(decision.partial==3){++st.cargo_kept;st.cargo_gain+=gain;}
            st.mix_gain+=gain;''')
r('  struct Window {',''+(p/'routes/timetable.inc').read_text()+(p/'routes/staged.inc').read_text()+(p/'routes/cargo.inc').read_text()+'\n  struct Window {')
r('    return best;\n  }\n\n  vector<Move> mixed_retime', """    if constexpr(CARGO_BEAM){
       Route group;
       bitset<12> colors;
       for(int i=lo;i<=hi;++i)for(int v:a[i].nodes){
          group.push_back(v);colors[g0[v]]=true;
       }
       if(group.size()<=8 && colors.count()<=3 && (hi-lo<=2) && Clock::now()<end){
          ++st.cargo_trials;
          auto deadline=min(end,Clock::now()+chrono::microseconds(4400));
          auto r=cargo_beam(group,before,old-best.gain,deadline,st,CARGO_BEAM==1?12:24);
          if(!r.empty()){
             if(!boundary_ok(before,after,r))abort();
             const int gain=old-r.size();
             best={{Unit{group,move(r),true,0}},gain,0,3};
          }
       }
    }
    return best;
  }

  vector<Move> mixed_retime""")
r('    for(const auto& pair:trial){',''+(p/'routes/staged_window.inc').read_text()+'\n    for(const auto& pair:trial){')
r('         if(c==d||(MIX_KIND!=3&&a[i].nodes.size()+a[j].nodes.size()>8))continue;',
   '''         if(c==d||(!STAGE_MIX&&MIX_KIND!=3&&a[i].nodes.size()+a[j].nodes.size()>8))continue;''')
r('\n};\n}\n\nint main(){','\n'+(p/'routes/patch.inc').read_text().replace('/*REVERSE_LAYERS*/',(p/'routes/reverse_layers.inc').read_text()).replace('/*FLAT_SET*/',(p/'routes/flat.inc').read_text())+(p/'routes/forest.inc').read_text().replace('/*FOREST_CLOSE*/',(p/'routes/forest_close.inc').read_text())+(p/'routes/tree.inc').read_text()+(p/'routes/solitary.inc').read_text()+(p/'routes/stitch.inc').read_text()+'\n};\n}\n\n#ifndef AHC072_UNIT_TEST\nint main(){')
r('  auto first=front(start+chrono::milliseconds(BUDGET_MS*38/100),0);','''  constexpr int front_ms=(PATCH_MODE||FRONT_REPEAT||CONSTRUCT)?BUDGET_MS*PATCH_FRONT_PCT/100:BUDGET_MS;
  const auto end_front=start+chrono::milliseconds(front_ms);
  auto first=front(start+chrono::milliseconds(front_ms*38/100),0);''')
r('auto second=front(start+chrono::milliseconds(BUDGET_MS*61/100),8301);','auto second=front(start+chrono::milliseconds(front_ms*61/100),8301);')
r('  const auto mid=start+chrono::milliseconds(BUDGET_MS*76/100);','  const auto mid=start+chrono::milliseconds(front_ms*76/100);')
r('const auto more=start+chrono::milliseconds(BUDGET_MS*92/100);','const auto more=start+chrono::milliseconds(front_ms*92/100);')
r('p.mixed_retime(a,start+chrono::milliseconds(BUDGET_MS*94/100)','p.mixed_retime(a,start+chrono::milliseconds(front_ms*94/100)')
r('  auto a=p.retime(first,mid,st,11241);', '  auto a=p.retime(first,mid,st,11241);\n  const auto tree_base=TREE_MODE?a:vector<Move>{};')
r('    auto x=p.mixed_retime(a,start+chrono::milliseconds(front_ms*94/100),st,6251874);',"""    if constexpr(SCHEDULE_MODE){
       auto on=p.support_timetable(a,start+chrono::milliseconds(front_ms*89/100),st,7122071);
       if(on.size()<a.size())a=move(on);
       if(a.size()<best.size())best=a;
    }
    auto x=p.mixed_retime(a,start+chrono::milliseconds(front_ms*94/100),st,6251874);""")
r('    auto y=p.mixed_retime(second,stop,st,65731);','    auto y=p.mixed_retime(second,end_front,st,65731);')
r('    if(Clock::now()<stop){\n       auto z=p.retime(move(a),stop,st,40924);','''    if(Clock::now()<end_front){
       auto z=p.retime(move(a),end_front,st,40924);''')
r('  cerr<<"frozen="','''  if constexpr(TREE_MODE){
     const auto t=Clock::now();
     const auto mid=t+(stop-t)*18/100;
     auto q=p.tree_sweep(tree_base,mid,st,TREE_MODE==1?6:8);
     if(q.size()<best.size())best=move(q);
  }
  if constexpr(CONSTRUCT){
     int retry=0;
     const auto deadline=PATCH_MODE?min(stop,Clock::now()+chrono::milliseconds(p.people<52?26:0)):stop;
     while(Clock::now()<deadline&&retry<8){
       auto x=p.forest_construct(deadline,st,CONSTRUCT,9927807+retry++);
       if(!x.empty()&&x.size()<best.size())best=move(x);
     }
  }
  if constexpr(BRANCH_PATCH) best=p.branch_patch(best,stop,st);
  else if constexpr(PATCH_MODE) best=p.patch_retime(move(best),stop,st);
  else if constexpr(FRONT_REPEAT) {
     if(Clock::now()<stop){
       const auto until=Clock::now()+(stop-Clock::now())/2;
       auto alt=front(until,24315);
       if(alt.size()<best.size())best=alt;
       auto mix=p.mixed_retime(alt,stop,st,55094);
       if(mix.size()<best.size())best=move(mix);
       if(Clock::now()<stop){
          auto another=p.retime(move(alt),stop,st,71151);
          if(another.size()<best.size())best=move(another);
       }
     }
  }
  cerr<<"frozen="''')
r('      <<" usec="','''      <<" tree_trials="<<st.tree_trials<<" tree_relaxed="<<st.tree_relaxed<<" tree_legal="<<st.tree_legal<<" tree_gain="<<st.tree_gain
      <<" single_trials="<<st.single_trials<<" single_accept="<<st.single_accept<<" single_saved="<<st.single_saved
      <<" join_nodes="<<st.join_nodes<<" join_shared="<<st.join_shared<<" join_gain="<<st.join_gain
      <<" forest_solved="<<st.forest_solved<<" forest_best="<<st.forest_best<<" forest_prefix="<<st.forest_prefix<<" forest_left="<<st.forest_left
      <<" cargo_trials="<<st.cargo_trials<<" cargo_kept="<<st.cargo_kept<<" cargo_gain="<<st.cargo_gain<<" cargo_states="<<st.cargo_states
      <<" bfs_hit="<<st.bfs_hit<<" bfs_miss="<<st.bfs_miss
      <<" stage_trials="<<st.stage_trials<<" stage_accept="<<st.stage_accept<<" stage_gain="<<st.stage_gain
      <<" stage_completions="<<st.stage_completions<<" patch_attempts="<<st.patch_attempts<<" patch_states="<<st.patch_states<<" patch_rstates="<<st.patch_rstates<<" patch_reverse="<<st.patch_reverse<<" patch_alt_exit="<<st.patch_alt_exit<<" patch_duplicate="<<st.patch_duplicate<<" patch_neutral="<<st.patch_neutral
      <<" schedule_trials="<<st.schedule_trials<<" schedule_rebuild="<<st.schedule_rebuild<<" schedule_accept="<<st.schedule_accept
      <<" schedule_gain="<<st.schedule_gain<<" schedule_maxspan="<<st.schedule_maxspan
      <<" patch_accept="<<st.patch_accept<<" patch_gains="<<st.patch_gains
      <<" usec="''')
s+='\n#endif\n'
ap=argparse.ArgumentParser()
ap.add_argument('--experimental-defaults',action='store_true')
ap.add_argument('--out',type=Path,default=p/'candidate.cpp')
a=ap.parse_args()
if not a.experimental_defaults:
 for key,val in json.loads((p/'profile.json').read_text()).items():
    s,n=re.subn(r'^#define '+key+r' [0-9]+$',f'#define {key} {val}',s,flags=re.MULTILINE)
    assert n==1,key
a.out.write_text(s)
