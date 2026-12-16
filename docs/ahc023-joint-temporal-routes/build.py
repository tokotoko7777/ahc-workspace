#!/usr/bin/env python3
from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('out',type=Path);p.add_argument('--time',type=int,default=1700)
p.add_argument('--level',type=int,default=0);p.add_argument('--rate',type=int,default=4)
p.add_argument('--fixed',action='store_true');p.add_argument('--verify',type=int,default=0)
p.add_argument('--shadow',action='store_true')
p.add_argument('--virtual',action='store_true')
p.add_argument('--region',type=int,default=0)
p.add_argument('--window',type=int,default=14)
p.add_argument('--change',type=int,default=155)
p.add_argument('--reserve',type=int,default=0)
p.add_argument('--hints',type=int,default=0)
p.add_argument('--tree-index',action='store_true')
p.add_argument('--tree-jump',action='store_true')
p.add_argument('--graph-ms',type=int,default=360)
p.add_argument('--tree-count',type=int,default=3200)
p.add_argument('--w-count',type=int,default=1200)
p.add_argument('--route',type=int,default=0)
p.add_argument('--route-cut',type=int,default=2)
p.add_argument('--route-sham',action='store_true')
p.add_argument('--route-tie',action='store_true')
p.add_argument('--route-value',type=int,default=24)
p.add_argument('--route-lanes',type=int,default=4)
p.add_argument('--dead-cache',action='store_true')
p.add_argument('--rotation',type=int,default=0)
p.add_argument('--route-tilt',type=int,default=0)
p.add_argument('--growth',type=int,default=-1)
p.add_argument('--boot-only',action='store_true')
p.add_argument('--boot-time',type=int,default=220)
p.add_argument('--adaptive',action='store_true')
p.add_argument('--regrow',type=int,default=0)
p.add_argument('--regrow-lanes',type=int,default=8)
p.add_argument('--static-only',action='store_true')
p.add_argument('--frontload',type=int,default=0)
p.add_argument('--frontmode',type=int,default=1)
p.add_argument('--cert-memo',action='store_true')
p.add_argument('--doorwork',type=int,default=0)
p.add_argument('--route-shape',type=int,default=0)
a=p.parse_args()
base=Path(__file__).resolve().parent
old=(base/'incumbent.cpp').read_text()
s=old
defines=[f'#define A23_TOTAL {a.time}']
if a.change!=155:s=s.replace('#define A23_CHANGE 155',f'#define A23_CHANGE {a.change}',1)
if a.static_only:defines.append('#define AHC023_GATE_POLICY 0')
if a.graph_ms!=360:defines.append(f'#define GRAPH_MS {a.graph_ms}')
if a.tree_index or a.tree_jump:
    marker="    vector<vector<pair<int,vector<int>>>> byType;"
    pos=s.index(marker,s.index("class CalendarPicker"))
    s=s[:pos]+s[pos:].replace(marker,marker+"\n    uint8_t firstGroup[LAST+2][LAST+2]{};",1)
    marker="                byType[e].emplace_back(s,move(pool[e][s]));"
    extra="""
            for(int e=1;e<=t;++e){
                int g=0;
                for(int d=1;d<=t+1;++d){
                    while(g<int(byType[e].size())&&byType[e][g].first<d)++g;
                    firstGroup[e][d]=g;
                }
            }"""
    s=s.replace(marker,marker+extra,1)
    marker="        int lastPlant=0,lastHarvest=0;"
    extra="""
        int firstAfter[LAST+2];
        firstAfter[hi+1]=hi+1;
        for(int d=hi;d>=lo;--d)firstAfter[d]=ancestor.plant.has(d)?firstAfter[d+1]:d;
"""
    pos=s.index(marker,s.index("class CalendarPicker"))
    s=s[:pos]+s[pos:].replace(marker,extra+marker,1)
    st=s.index("                        for(auto& [s,group]:byType[d]){")
    en=s.index("                    }else for(int j:byEnd[d])",st)
    s=s[:st]+(base/('tree_jump.part' if a.tree_jump else 'tree_index.part')).read_text()+s[en:]
if a.route:
    defines += [f'#define A23_ROUTE_CUT {a.route_cut}',f'#define A23_ROUTE_LANES {a.route_lanes}',
                f'#define A23_ROUTE_TIE {int(a.route_tie)}',f'#define A23_ROUTE_SHAM {int(a.route_sham)}',
                f'#define A23_ROUTE_VALUE {a.route_value}',f'#define A23_ROT_TILT {a.route_tilt}']
    marker="    const vector<int>& parent;\n    const vector<vector<int>>& children;"
    assert marker in s
    s=s.replace(marker,"    vector<int> parent;\n    vector<vector<int>> children;",1)
    marker="    int slabTried="
    s=s.replace(marker,(base/'reparent.part').read_text()+'\n'+
                ((base/'route_rotation.part').read_text()+'\n' if a.rotation else '')+marker,1)
    marker="    Planner plan(root,t,crop,parent,child,order,ans);"
    s=s.replace(marker,marker+'\n    plan.setActualGraph(adj);',1)
    marker="        ++passes;\n        if constexpr(SLAB_FREQ>0)"
    s=s.replace(marker,'        ++passes;\n'
                      f'        if(passes%{a.route}==0){{plan.routeMove(mutableCells[rng.index(mutableCells.size())],rng);continue;}}\n'
                      '        if constexpr(SLAB_FREQ>0)',1)
    if a.rotation:
        marker='        ++passes;\n'
        s=s.replace(marker,marker+f'        if(passes%{a.rotation}==0){{plan.rotateRoute(mutableCells[rng.index(mutableCells.size())],rng);continue;}}\n',1)
        marker="    auto candidate=plan.tasks();"
        s=s.replace(marker,marker+'''
    cerr<<" rot_n="<<plan.rotateCalls<<" rot_legal="<<plan.rotateLegal<<" rot_kept="<<plan.rotateKept
        <<" rot_y="<<plan.rotateGain<<" rot_cut="<<plan.rotateCut<<' ';
''',1)
    if a.route_shape:
        old='plan.routeMove(mutableCells[rng.index(mutableCells.size())],rng);'
        new=('int pick=mutableCells[rng.index(mutableCells.size())];'
             f'for(int z=1;z<{a.route_shape};++z){{int q=mutableCells[rng.index(mutableCells.size())];'
             'if(plan.routeDistance[q]<plan.routeDistance[pick])pick=q;}plan.routeMove(pick,rng);')
        assert s.count(old)==1
        s=s.replace(old,new,1)
    marker="    auto candidate=plan.tasks();"
    s=s.replace(marker,marker+"""
    cerr<<" route_tests="<<plan.routeTests<<" route_legal="<<plan.routeLegal<<" route_kept="<<plan.routeKept
        <<" route_gain="<<plan.routeGain<<" route_cut="<<plan.routeCleared<<" route_hops="<<plan.routeHop
        <<" route_tie="<<plan.routeSame<<' ';
    for(int k=0;k<3;++k)cerr<<" rq"<<k<<'='<<plan.routeTrialBand[k]<<" rk"<<k<<'='<<plan.routeKeepBand[k]
                       <<" rg"<<k<<'='<<plan.routeGainBand[k]<<' ';
""",1)
if a.dead_cache:
    marker="    int root,t;\n    int weight"
    assert s.count(marker)==1
    s=s.replace(marker,"    int root,t;\n"+(base/'negative_cache.part').read_text()+"\n    int weight",1)
    marker="        for(auto x:lane[v])owner[x.id]=-1;"
    assert s.count(marker)==1
    s=s.replace(marker,"        for(auto x:lane[v]){book(x.id,1);owner[x.id]=-1;}",1)
    marker="            owner[x.id]=v;"
    assert s.count(marker)==1
    s=s.replace(marker,marker+"book(x.id,-1);",1)
    marker="        diag.initial=total();"
    s=s.replace(marker,"        initDeadCache();\n"+marker,1)
    marker="        auto [value,next]=fit(v,1,t,true);"
    assert s.count(marker)==1
    s=s.replace(marker,'''
        Phases up,down;
        for(int a=parent[v];a>=0;a=parent[a])up.merge(ownBlock[a]);
        for(int c:children[v])down.merge(subEvents[c]);
        if(!keepTie&&cachedReject(v,old,up,down))return false;
        auto [value,next]=picker.solve(1,t,up,down,owner,v);
        if(!keepTie&&value<=old)rememberBound(v,value,up,down);
''',1)
    marker="    auto candidate=plan.tasks();"
    s=s.replace(marker,marker+'''
    cerr<<" cache_hit="<<plan.cacheHits()<<" cache_queries="<<plan.cacheQueries()
        <<" cache_records="<<plan.cacheRecords()<<' ';
''',1)
    marker="    vector<vector<Slot>> lane;"
    assert s.count(marker)==1
    s=s.replace(marker,'''
    int cacheHits()const{return deadHit;}
    int cacheQueries()const{return deadTest;}
    int cacheRecords()const{return deadSave;}
'''+marker,1)
if a.route or a.dead_cache:
    marker="if(lane[v].empty() || subLeaves[v].empty())return false;"
    assert s.count(marker)==1
    s=s.replace(marker,"if(children[v].empty() || lane[v].empty() || subLeaves[v].empty())return false;",1)
    marker="        const auto gm=Clock::now();"
    assert s.count(marker)==1
    s=s.replace(marker,"""        if(!exact_valid(root,t,crop,adj,candidate)){
            plan.diag.fallback=1;plan.diag.raw=plan.diag.initial;
            cerr<<" route_fallback=1 ";
            return plan.diag;
        }
"""+marker,1)
if a.virtual:
    marker='    int witnessMove(int a,int b,int lo,int hi,bool reverseOrder,int rent=false,double temp=0.0,Rng* thermal=nullptr) {'
    assert s.count(marker)==1
    s=s.replace(marker,(base/'virtual_single.part').read_text()+'\n'+marker+'\n        if(b<0 && !rent)return virtualSingle(a,lo,hi,temp,thermal);')
    marker='<<" witness_pair="'
    s=s.replace(marker,'<<" virtual_n="<<real.virtualCalls<<" virtual_same="<<real.virtualSame<<" virtual_preserved="<<real.virtualSavings '+marker)
if a.fixed:defines+=['#define A23_FX_GRAPH 100',f'#define A23_FX_TREE {a.tree_count}',f'#define A23_FX_CHANGE {a.w_count}']
if a.level:
    defines += [f'#define A23_JOINT_HINTS {a.hints}',f'#define A23_JOINT_LEVEL {a.level}',f'#define A23_JOINT_RATE {a.rate}',f'#define A23_JOINT_VERIFY {a.verify}',f'#define A23_JOINT_SHADOW {int(a.shadow)}']
    marker='    void suggestWitness(Clock::time_point stop,int style,int level,int fixed=0,int rent=0) {'
    assert s.count(marker)==1
    s=s.replace(marker,(base/('joint.part' if a.hints else 'joint_first.part')).read_text()+'\n'+marker+'\n        prepareExchange();')
    marker='            int y=A23_CERTIFICATE&&i%A23_CERT_EVERY==A23_CERT_EVERY-1?certificateMove(v,rng,A23_CERTIFICATE)'
    assert s.count(marker)==1
    s=s.replace(marker,'            int y=i%A23_JOINT_RATE==A23_JOINT_RATE-1?jointMove(rng,A23_JOINT_LEVEL,i):\n'+marker.removeprefix("            int y="))
    marker='<<" witness_pair="'
    s=s.replace(marker,'<<" joint_calls="<<real.jointCalls<<" joint_leaves="<<real.jointLeaves<<" joint_bfs="<<real.jointBfs<<" joint_tree="<<real.jointTree<<" joint_kept="<<real.jointKeep<<" joint_gain="<<real.jointPoint<<" joint_edits="<<real.jointEdits<<" joint_dropmask="<<real.jointDrop<<" joint_fail="<<real.jointUnreachable\n                '+marker.removeprefix("            int y="))
if a.region:
    defines += [f'#define A23_REGION_WINDOW {a.window}',f'#define A23_REGION_RATE {a.region}',f'#define A23_REGION_RESERVE {a.reserve}']
    marker='    void suggestWitness(Clock::time_point stop,int style,int level,int fixed=0,int rent=0) {'
    assert s.count(marker)==1
    s=s.replace(marker,(base/'region.part').read_text()+'\n'+marker)
    needle='            net+=y;'
    # Add a genuinely separate operator rather than two proposals for 1 trial.
    if a.reserve:
        s=s.replace('        const auto begin=Clock::now();\n        auto best=tasks();',
                    '        const auto begin=Clock::now();\n        auto best=tasks();')
    st=s.index('            int y=',s.index(marker))
    s=s[:st]+s[st:].replace('            int y=', '            int y=i%A23_REGION_RATE==A23_REGION_RATE-2?regionMove(v,rng,stop):',1)
    marker='<<" witness_pair="'
    s=s.replace(marker,'<<" region_calls="<<real.regionCalls<<" region_valid="<<real.regionValid<<" region_kept="<<real.regionKept<<" region_gain="<<real.regionGain<<" region_states="<<real.regionStates '+'\n                '+marker)
if a.growth>=0:
    defines += [f'#define A23_BOOT_MODE {a.growth}',f'#define A23_BOOT_ONLY {int(a.boot_only)}',f'#define A23_BOOT_TIME {a.boot_time}']
    marker="    void suggestWitness(Clock::time_point stop,int style,int level,int fixed=0,int rent=0) {"
    assert s.count(marker)==1
    s=s.replace(marker,(base/'chrono_growth.part').read_text()+'\n'+marker,1)
    marker="    gate_lns::Diagnostic diag;\n    if constexpr(AHC023_GATE_POLICY!=0)"
    assert s.count(marker)==1
    mix="""
    {
        using gate_lns::Clock;
        gate_lns::PhaseAccess growth(t,root,crops,adj,{});
        const auto stage=std::min(stop-std::chrono::milliseconds(800),
                                  Clock::now()+std::chrono::milliseconds(A23_BOOT_TIME));
        const int initial=growth.constructByJob(stage,A23_BOOT_MODE,A23_BOOT_ONLY);
        auto jobs=growth.tasks();
        const auto scan=Clock::now();
        std::cerr<<" boot_n="<<growth.bootTest<<" boot_kept="<<growth.bootKept<<" boot_score="<<initial
                 <<" boot_relax="<<growth.bootRelax<<' ';
        if(!A23_BOOT_ONLY){
            gate_lns::PhaseAccess refined(t,root,crops,adj,jobs);
            auto [v,z]=refined.append(jobs,stop-std::chrono::milliseconds(330),stop);
            refined.suggestWitness(stop,A23_STYLE,A23_DEPTH);
            jobs=refined.tasks();
            std::cerr<<" grow_append="<<v<<" grow_polish="<<refined.actualNet
                     <<" boot_polish_trials="<<refined.witnessTrials<<' ';
        }
        int area=0;for(auto u:jobs)area+=crops[u.crop].end-crops[u.crop].start+1;
        if(!gate_lns::exact_valid(root,t,crops,adj,jobs)){
            // Standalone legal fallback from original static construction.
            std::cerr<<" boot_fallback=1 ";
            jobs=result;area=0;
            for(auto x:jobs)area+=crops[x.crop].end-crops[x.crop].start+1;
        }
        std::cerr<<"area="<<area<<'\\n';
        std::cout<<jobs.size()<<'\\n';
        for(auto [id,v,d]:jobs)std::cout<<id+1<<' '<<v/w<<' '<<v%w<<' '<<d<<'\\n';
        return 0;
    }
"""
    s=s.replace(marker,mix+"\n"+marker,1)
if a.adaptive:
    marker="    int passes=0;\n    while(!mutableCells.empty()"
    replace="""    int passes=0;
    int stagnant=0;
    int lastLevel=plan.total(),q=0;
    auto earlyStart=Clock::now(),lastAssessment=earlyStart;
    while(!mutableCells.empty()"""
    assert s.count(marker)==1
    s=s.replace(marker,replace,1)
    marker="        ++passes;"
    extra="""
        if(!A23_FX_TREE&&passes%500==0){
            const auto now=Clock::now();
            if(now-lastAssessment>=chrono::milliseconds(45)){
                const int level=plan.total();
                if(level-lastLevel<11)++stagnant;else stagnant=0;
                lastLevel=level;lastAssessment=now;++q;
                if(stagnant>=3&&now-earlyStart>=chrono::milliseconds(600))break;
            }
        }
"""
    assert s.count(marker)==1
    s=s.replace(marker,marker+extra,1)
    marker="    auto candidate=plan.tasks();"
    extra="""
    const int freed=clamp(int(chrono::duration_cast<chrono::milliseconds>(treeStop-Clock::now()).count()),0,325);
    cerr<<" adaptive_freed="<<freed<<" adaptive_checks="<<q<<' ';
"""
    s=s.replace(marker,extra+marker,1)
    marker="const auto opt=stop-chrono::milliseconds(A23_ARM?A23_CHANGE:0);"
    assert s.count(marker)==1
    s=s.replace(marker,"const auto opt=stop-chrono::milliseconds(A23_ARM?A23_CHANGE+(freed*2/3):0);",1)
if a.regrow:
    defines.append(f'#define A23_REGROW_LANES {a.regrow_lanes}')
    marker="    void suggestWitness(Clock::time_point stop,int style,int level,int fixed=0,int rent=0) {"
    assert s.count(marker)==1
    s=s.replace(marker,(base/'region_growth.part').read_text()+'\n'+marker,1)
    st=s.index('            int y=',s.index(marker))
    s=s[:st]+s[st:].replace('            int y=',f'            int y=i%{a.regrow}=={a.regrow-1}?regionGrowthMove(v,rng,stop):',1)
    marker='<<" witness_pair="'
    s=s.replace(marker,'''<<" regrow_n="<<real.regrowCalls<<" regrow_built="<<real.regrowBuilt<<" regrow_kept="<<real.regrowKept
                <<" regrow_gain="<<real.regrowGain<<" regrow_released="<<real.regrowReleased
                <<" regrow_tests="<<real.regrowTry '''+marker,1)
if a.frontload:
    assert a.level
    marker="    void suggestWitness(Clock::time_point stop,int style,int level,int fixed=0,int rent=0) {"
    assert s.count(marker)==1
    s=s.replace(marker,(base/'frontload.part').read_text()+'\n'+marker,1)
    st=s.index('            int y=',s.index(marker))
    s=s[:st]+s[st:].replace('            int y=',f'            int y=i%{a.frontload}=={a.frontload-1}?frontloadMove(v,rng,{a.frontmode},stop):',1)
    marker='<<" witness_pair="'
    s=s.replace(marker,'''<<" front_n="<<real.frontN<<" front_plan="<<real.frontPlan<<" front_try="<<real.frontTry
                <<" front_gate="<<real.frontGate<<" front_gain="<<real.frontGain<<" front_jobs="<<real.frontJobs '''+marker,1)
if a.cert_memo:
    marker="    bool reachableQuestion(int v,int d,bool avoiding) {"
    assert s.count(marker)==1
    s=s.replace(marker,(base/'cert_memo.part').read_text()+'\n'
                      '    bool reachableQuestion(int v,int d,bool avoiding) {return queryCachedQuestion(v,d,avoiding);}\n'
                      '    bool rawReachableQuestion(int v,int d,bool avoiding) {',1)
    marker="        demand[0][x.p][v]=demand[1][end][v]=set;"
    assert s.count(marker)==1
    s=s.replace(marker,marker+"""
        for(int d=x.p;d<end;++d)keyPhase[d].flipWall(v,set);
        keyPhase[x.p-1].flipTodo(v,demand[0][x.p][v] || (x.p>1&&demand[1][x.p-1][v]));
        keyPhase[end].flipTodo(v,demand[1][end][v] || (end<t&&demand[0][end+1][v]));
""",1)
    marker="    void resetPlanting(const vector<Task>& a) {"
    s=s.replace(marker,marker+"\n        keyPhase.fill({});",1)
    marker='<<" witness_pair="'
    s=s.replace(marker,'<<" cert_memo_n="<<real.certMemoTouches<<" cert_memo_hit="<<real.certMemoHits '+marker,1)
if a.doorwork:
    assert a.level and a.hints
    marker="    void suggestWitness(Clock::time_point stop,int style,int level,int fixed=0,int rent=0) {"
    assert s.count(marker)==1
    s=s.replace(marker,(base/'gate_relocate.part').read_text()+'\n'+marker,1)
    st=s.index('            int y=',s.index(marker))
    s=s[:st]+s[st:].replace('            int y=',f'            int y=i%{a.doorwork}=={a.doorwork-1}?workDoorMove(v,rng,stop):',1)
    marker='<<" witness_pair="'
    s=s.replace(marker,'''<<" workdoor_n="<<real.doorWorkN<<" workdoor_plan="<<real.doorWorkPlan<<" workdoor_bfs="<<real.doorWorkExact
                <<" workdoor_kept="<<real.doorWorkKept<<" workdoor_gain="<<real.doorWorkGain<<" workdoor_lost="<<real.doorWorkLost
                <<" workdoor_moved="<<real.doorWorkMoved '''+marker,1)
a.out.write_text('\n'.join(defines)+'\n'+s)
