#!/usr/bin/env python3
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'parent-longtail.cpp').read_text()
code=(p.parent/'proposal'/'phase_boundary_quotient.hpp').read_text()+'\n'+(p/'turnstile-libquotient.inc').read_text()
cut=s.index('#ifndef AHC023_GATE_TEST_ONLY\nint main() {')
anchor='Diagnostic improve(int root,int t,const vector<Crop>& crop,const vector<int>& parent,'
assert s.count(anchor)==1
s=s.replace(anchor,'''#ifndef A23_MODE_STAGE_EARLY
#define A23_MODE_STAGE_EARLY 0
#endif
#ifndef A23_MODE_PROBE_TREE
#define A23_MODE_PROBE_TREE 0
#endif
int phase_turn_hook(int root,int t,const vector<Crop>& crop,const vector<vector<int>>& adj,
                    vector<Task>& ans,gate_lns::Clock::time_point until);

'''+anchor,1)
# The forward declaration is in gate_lns, and the implementation uses the stage width set by main.
cut=s.index('#ifndef AHC023_GATE_TEST_ONLY\nint main() {')
s=s[:cut]+code+'''namespace turn23 {
int hdim=20,wdim=20;
}
namespace gate_lns {
int phase_turn_hook(int root,int t,const vector<Crop>& crop,const vector<vector<int>>& adj,
                    vector<Task>& ans,Clock::time_point until){
    auto state=turn23::run(root,t,turn23::hdim,turn23::wdim,crop,adj,ans,until,A23_TURN_ARM,A23_TURN_LIMIT);
    turn23::report(state);
    return int(state.activeGain);
}
}
'''+s[cut:]
anchor='        const auto gm=Clock::now();\n        PhaseAccess real(t,root,crop,adj,candidate);'
assert s.count(anchor)==1
s=s.replace(anchor,'''        if constexpr(A23_MODE_PROBE_TREE){ans=std::move(candidate);return plan.diag;}
        if constexpr(A23_MODE_STAGE_EARLY&&A23_TURN_ARM){
            const auto now=Clock::now();
            plan.diag.raw+=phase_turn_hook(root,t,crop,adj,candidate,std::min(now+chrono::milliseconds(A23_TURN_MS),
                                                                           stop-chrono::milliseconds(45)));
        }
'''+anchor,1)
a='    const auto stop=gate_lns::Clock::now()+std::chrono::milliseconds(A23_TOTAL);'
assert s.count(a)==1
s=s.replace(a,'''    const auto start=gate_lns::Clock::now();
    const auto totalStop=start+std::chrono::milliseconds(A23_TOTAL);
    const auto stop=totalStop-std::chrono::milliseconds(A23_TURN_ARM&&!A23_MODE_STAGE_EARLY?A23_TURN_MS:0);''')
g='    const int n=h*w, root=entrance_row*w;'
assert s.count(g)==1
s=s.replace(g,g+'\n    turn23::hdim=h;turn23::wdim=w;',1)
b='#ifdef AHC023_GATE_DIAGNOSTICS\n    std::cerr << "GATE "'
assert s.count(b)==1
s=s.replace(b,'''    if constexpr(A23_TURN_ARM&&!A23_MODE_STAGE_EARLY){
        auto z=turn23::run(root,t,h,w,crops,adj,result,totalStop-std::chrono::milliseconds(12),A23_TURN_ARM,A23_TURN_LIMIT);
        diag.raw+=z.activeGain;
        turn23::report(z);
    }
'''+b,1)
# Macros must be visible to the early hook as well as main.
s='''#ifndef A23_TURN_ARM
#define A23_TURN_ARM 0
#endif
#ifndef A23_TURN_MS
#define A23_TURN_MS 180
#endif
#ifndef A23_TURN_LIMIT
#define A23_TURN_LIMIT 80
#endif
'''+s
(p/'engine-libquotient.cpp').write_text(s)
