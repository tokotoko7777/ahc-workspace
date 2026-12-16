
from pathlib import Path
import sys
p=Path(__file__).resolve().parent
s=(p/'incumbent.cpp').read_text()
s=(p/'single_blocker_index.hpp').read_text()+'\n'+s
def put(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
for name,val in [('A23_TOTAL',1700),('A23_SHARE',1),('A23_FX_TREE',0),('A23_FX_GRAPH',0),('A23_ARM',0),
                  ('A23_FX_CHANGE',0),('A23_CHANGE',200),('A23_DEPTH',4),('A23_LIMIT',12),('A23_STYLE',0),('A23_GATE_RANK',2),('A23_TYPES',192),('A23_FLAT',0),('A23_DIRTY',0),('A23_RENT',0),('A23_ALIGN',0),('A23_ALIGN_MODE',2),('A23_FX_ALIGN',0),('A23_LEAF_FLOW',0),('A23_EXACT_PAIR',0)]:
 s=f'#ifndef {name}\n#define {name} {val}\n#endif\n'+s
put('const auto stop=gate_lns::Clock::now()+std::chrono::milliseconds(1700);','const auto stop=gate_lns::Clock::now()+std::chrono::milliseconds(A23_TOTAL);')
part=(p/'globalphase.part').read_text().replace('GLOBAL_PHASE_SHARE','A23_SHARE')
put('    void paint(int v,Slot x,int set) {',part+'\n    void paint(int v,Slot x,int set) {')
put('for(int d=1;d<=t;++d){phase(0,d);phase(1,d);}', 'phaseRange(1,t);')
put('for(auto x:chosen)for(int d=x.p;d<=crops[x.id].end;++d){phase(0,d);phase(1,d);}','for(auto x:chosen)phaseRange(x.p,crops[x.id].end);')
put('''                phase(k,d);
            }
        }
        auto [now,schedule]=proposal(v);''','''                if constexpr(!A23_SHARE)phase(k,d);
            }
        }
        if constexpr(A23_SHARE)for(auto x:old)phaseRange(x.p,crops[x.id].end);
        auto [now,schedule]=proposal(v);''')
put('''    pair<int,vector<Slot>> proposal(int v) {''','''    pair<int,vector<Slot>> proposal(int v,int lo=1,int hi=LAST,int forbid=-1) {
        hi=min(hi,t);''')
put('''        firstAllowed=1;
        for(int e=1;e<=t;++e){''','''        firstAllowed=lo;
        for(int e=1;e<=hi;++e){''')
put('''auto id=find_if(g.begin(),g.end(),[&](int z){return !used[z];});''','''auto id=find_if(g.begin(),g.end(),[&](int z){return z!=forbid&&!used[z];});''')
put('for(int e=t;e>=1;)','for(int e=hi;e>=1;)')
put('return {dp[t],move(picked)};','return {dp[hi],move(picked)};')
put('''            if(occ[e])firstAllowed=e+1;''','''            if(occ[e])firstAllowed=max(firstAllowed,e+1);''')
put('    pair<int,int> append(vector<Task>& answer, Clock::time_point stop) {',(p/'release.part').read_text()+(p/'path.part').read_text()+(p/'rank_door.part').read_text()+(p/'witness.part').read_text()+(p/'paired.part').read_text()+'\n    pair<int,int> append(vector<Task>& answer, Clock::time_point stop) {')
put('if(Clock::now()>=stop)break;','if(!A23_FX_GRAPH&&Clock::now()>=stop)break;')
put('for(int j=0;Clock::now()<stop;++j){','for(int j=0;A23_FX_GRAPH?j<A23_FX_GRAPH:Clock::now()<stop;++j){')
put('if(Clock::now()<treeStop)plan.reopt(v);','if(A23_FX_TREE||Clock::now()<treeStop)plan.reopt(v);')
put('while(!mutableCells.empty()&&Clock::now()<treeStop) {','int passes=0;\n    while(!mutableCells.empty()&&(A23_FX_TREE?passes<A23_FX_TREE:Clock::now()<treeStop)) {\n        ++passes;')
put('''        auto [gain,tries]=real.append(candidate,stop);
        plan.diag.raw+=gain;''','''        auto [gain,tries]=real.append(candidate,stop-chrono::milliseconds(A23_ARM?A23_CHANGE:0));
        plan.diag.raw+=gain;
        if constexpr(A23_ARM==1){
            real.suggestRelease(stop,A23_STYLE,A23_DEPTH,A23_LIMIT,A23_FX_CHANGE);
            candidate=real.tasks();
            plan.diag.raw+=real.actualNet;
            cerr<<"gate_proposals="<<real.releaseTried<<" gate_accept="<<real.releaseAccepted
                <<" gate_area="<<real.maskCells<<" gate_fit="<<real.tryCells<<" candidate_n="<<real.candidatesSeen
                <<" rescue="<<real.relocated<<" gross="<<real.archiveGain<<" lost="<<real.lostValue
                <<" gate_gain="<<real.actualNet<<' ';
        }''')
put('    std::cout<<result.size()', '''    std::cerr<<"area="<<diag.raw<<'\\n';
    std::cout<<result.size()''')
put('        used[x.id]=set;','        used[x.id]=set;\n        recordPathLayer(v,x,set);')
put('''        }
        plan.diag.raw+=gain;''','''        }
        plan.diag.raw+=gain;''') if False else None
put('''                <<" gate_gain="<<real.actualNet<<' ';
        }''','''                <<" gate_gain="<<real.actualNet<<' ';
        }
        if constexpr(A23_ARM==2){
            real.suggestPath(stop,A23_STYLE,A23_DEPTH,A23_FX_CHANGE);
            candidate=real.tasks();
            plan.diag.raw+=real.actualNet;
            cerr<<"path_proposals="<<real.pathTrials<<" path_fit="<<real.pathFit<<" path_kept="<<real.pathKept
                <<" path_rescue="<<real.pathRescue<<" second_door="<<real.pathDoor
                <<" second_kept="<<real.pathDoorKept<<" path_gain="<<real.pathGain<<' ';
        }''')
put('p=blockers(A23_GATE_RANK!=0);','''p=blockers(A23_GATE_RANK!=0&&A23_GATE_RANK<4);
                if constexpr(A23_GATE_RANK>=4){
                    auto [real,base]=rankDoor(p, A23_TYPES);
                    endpointCommon+=real;endpointAlready+=base;
                    erase_if(p,[](auto x){return x.quick<=0;});
                }''')
put('''            if(p.empty()||since>=3||k%16==0){''','''            if(p.empty()||since>=(A23_GATE_RANK>=4?12:3)||k%(A23_GATE_RANK>=4?84:16)==0){''')
put('int candidatesSeen=0,maskCells=0,tryCells=0,actualNet=0,archiveGain=0,lostValue=0;',
    'int candidatesSeen=0,maskCells=0,tryCells=0,actualNet=0,archiveGain=0,lostValue=0,endpointCommon=0,endpointAlready=0;')
put('''<<" gate_gain="<<real.actualNet<<' ';''','''<<" gate_gain="<<real.actualNet<<" common="<<real.endpointCommon<<" already="<<real.endpointAlready<<' ';''')
put('if constexpr(A23_GATE_RANK==1)return',
    'if constexpr(A23_GATE_RANK>=4)return int64_t(z.quick)*100/(4+reward(z.id))+min(4,z.daycount);\n                        if constexpr(A23_GATE_RANK==1)return')
put('    vector<int> seen, low;','''    vector<int> seen, low;
    vector<array<uint16_t,4>> links;
    vector<uint8_t> deg;
    auto linksFrom(int v)const {
        std::span<const uint16_t> a(links[v].data(), deg[v]);
        return a;
    }''')
put('''        initializeTypeIndex();
        for(auto a:tasks)''','''        initializeTypeIndex();
        if constexpr(A23_FLAT){
            links.resize(n);deg.resize(n);
            for(int i=0;i<n;++i){assert(graph[i].size()<=4);deg[i]=graph[i].size();copy(graph[i].begin(),graph[i].end(),links[i].begin());}
        }
        for(auto a:tasks)''')
a='''        for(int u:graph[v]){
            if(u==parent||wall[u])continue;'''
method='''           :
           '''
assert s.count(a)==2
if True:
    # Greedy reduction of vector-object lookup, preserving neighbor order.
    block='''        for(int it=0, cnt=A23_FLAT?deg[v]:graph[v].size();it<cnt;++it){
            int u=A23_FLAT?links[v][it]:graph[v][it];
            if(u==parent||wall[u])continue;'''
    s=s.replace(a,block)
put('for(auto x:chosen)phaseRange(x.p,crops[x.id].end);','''if constexpr(A23_DIRTY)recalcNew(chosen);
        else for(auto x:chosen)phaseRange(x.p,crops[x.id].end);''')
put('if constexpr(A23_SHARE)for(auto x:old)phaseRange(x.p,crops[x.id].end);',
    '''if constexpr(A23_SHARE){if constexpr(A23_DIRTY)recalcNew(old);else for(auto x:old)phaseRange(x.p,crops[x.id].end);}''')
put('''                <<" second_kept="<<real.pathDoorKept<<" path_gain="<<real.pathGain<<' ';
        }''','''                <<" second_kept="<<real.pathDoorKept<<" path_gain="<<real.pathGain<<' ';
        }
        if constexpr(A23_ARM==3){
            real.suggestWitness(stop,A23_STYLE,A23_DEPTH,A23_FX_CHANGE,A23_RENT);
            candidate=real.tasks();plan.diag.raw+=real.actualNet;
            cerr<<"witness_trials="<<real.witnessTrials<<" witness_kept="<<real.witnessKept<<" witness_refresh="<<real.witnessRefresh
                <<" witness_pair="<<real.witnessBatches<<" witness_regrown="<<real.witnessReleased
                <<" witness_gain="<<real.witnessGain<<' ';
        }''')
put('''#ifdef AHC023_SIBLING_FLOW
// #include''', '''#if defined(AHC023_SIBLING_FLOW) || A23_LEAF_FLOW
// #include''')
put('} // namespace gate_lns','' + (p/'leaf_align.part').read_text() + '\n} // namespace gate_lns')
target='''    for(auto it=order.rbegin();it!=order.rend();++it) {
        int cell=*it;
        if(cell!=root&&children[cell].empty()) {'''
assert target in s
i=s.index(target)
s=s[:i]+'''#if A23_LEAF_FLOW
    {
        std::vector<ParallelIntervalJob> jobs;std::vector<int> cells;
        jobs.reserve(crops.size());
        for(const auto& x:crops)jobs.push_back({x.start,x.end,x.end-x.start+1});
        for(auto it=order.rbegin();it!=order.rend();++it)if(*it!=root&&children[*it].empty())cells.push_back(*it);
        if(!cells.empty()){
            auto assignment=pack_parallel_intervals(t,cells.size(),jobs);
            for(int i=0;i<int(cells.size());++i)for(int job:assignment[i]){
                used[job]=1;
                result.push_back({job,cells[i],crops[job].start});
            }
        }
    }
#else
'''+s[i:]
turn='#ifndef AHC023_STATIC_LEAVES'
assert s.count(turn)==1
s=s.replace(turn,'''#endif
    if constexpr(A23_ALIGN>0||A23_LEAF_FLOW){
        if constexpr(A23_ALIGN>0){
            auto layer=gate_lns::alignLeafCalendars(order,parent,children,crops,root,t,result,
                gate_lns::Clock::now()+std::chrono::milliseconds(A23_ALIGN),A23_ALIGN_MODE,A23_FX_ALIGN);
            std::cerr<<"align_attempt="<<layer.tried<<" align_kept="<<layer.kept
                <<" align_start="<<layer.objective0<<" align_end="<<layer.objective<<" align_leaves="<<layer.leaves<<' ';
        }
        for(int v:order)if(children[v].empty()){
            std::fill(events[v].begin(),events[v].end(),0);
#ifdef AHC023_PHASE_WINDOWS
            std::fill(planting[v].begin(),planting[v].end(),0);
            std::fill(harvesting[v].begin(),harvesting[v].end(),0);
#endif
        }
        for(auto [job,v,d]:result){
            const int e=crops[job].end;
            events[v][d]=events[v][e]=1;
#ifdef AHC023_PHASE_WINDOWS
            planting[v][d]=harvesting[v][e]=1;
#endif
        }
    }
#ifndef AHC023_STATIC_LEAVES''')
put('''        for(auto& [v,prior]:saved){
            auto [z,plan]=witnessProposal(v,lo,hi,rent);''','''        bool solved=false;
        if constexpr(A23_EXACT_PAIR){
            if(b>=0&&hi-lo+1<=24){
                ++exactPairTried;
                if(witnessIndependent(a,b,lo,hi)){
                    const auto plan=pairedCalendar(a,b,lo,hi);
                    solved=true;++exactPairOk;exactPairTotal+=plan.value;
                    if(plan.value>loss){
                        exactPairSaved+=plan.value-loss;
                        witnessGain+=plan.value-loss;++witnessKept;witnessReleased+=loss;++witnessBatches;
                        for(auto x:plan.a){witnessPaint(a,x,1);lanes[a].push_back(x);}
                        for(auto x:plan.b){witnessPaint(b,x,1);lanes[b].push_back(x);}
                        return plan.value-loss;
                    }
                }
            }
        }
        if(!solved)for(auto& [v,prior]:saved){
            auto [z,plan]=witnessProposal(v,lo,hi,rent);''')
put('''<<" witness_gain="<<real.witnessGain<<' ';''','''<<" witness_gain="<<real.witnessGain<<" two_lane="<<real.exactPairTried
                <<" two_lane_exact="<<real.exactPairOk<<" two_lane_gains="<<real.exactPairSaved<<' ';''')
(p/'engine.cpp').write_text(s)
