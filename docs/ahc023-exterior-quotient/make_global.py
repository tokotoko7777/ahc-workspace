from pathlib import Path
p=Path(__file__).parent
s=(p/"candidate.cpp").read_text()
s='#ifndef GLOBAL_PHASE_SHARE\n#define GLOBAL_PHASE_SHARE 1\n#endif\n'+s
look="    void paint(int v,Slot x,int set) {"
assert s.count(look)==1
s=s.replace(look,(p/"globalphase.part").read_text()+"\n"+look,1)
s=s.replace("for(int d=1;d<=t;++d){phase(0,d);phase(1,d);}","phaseRange(1,t);")
s=s.replace("for(auto x:chosen)for(int d=x.p;d<=crops[x.id].end;++d){phase(0,d);phase(1,d);}","for(auto x:chosen)phaseRange(x.p,crops[x.id].end);")
s=s.replace("        for(int d=a;d<=b;++d){phase(0,d);phase(1,d);}","        phaseRange(a,b);")
s=s.replace("                phase(k,d);\n            }\n        }\n        auto [now,schedule]=proposal(v);","                if constexpr(!GLOBAL_PHASE_SHARE)phase(k,d);\n            }\n        }\n        if constexpr(GLOBAL_PHASE_SHARE)for(auto x:old)phaseRange(x.p,crops[x.id].end);\n        auto [now,schedule]=proposal(v);")
s=s.replace("pair<int,int> append(vector<Task>& answer, Clock::time_point stop) {","pair<int,int> append(vector<Task>& answer, Clock::time_point stop,int fixed=0) {")
s=s.replace("for(int j=0;Clock::now()<stop;++j){","for(int j=0;fixed?j<fixed:Clock::now()<stop;++j){")
(p/"global_phase.cpp").write_text(s)
