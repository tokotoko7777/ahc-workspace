#!/usr/bin/env python3
from pathlib import Path
p=Path(__file__).resolve().parent
x=(p/'mix.cpp').read_text()
def sub(before,after):
 global x
 assert x.count(before)==1, before
 x=x.replace(before,after)
sub('    int qf_small_end=0;\n','    int qf_small_end=0;\n    int anchor_keep=0;\n    std::vector<std::vector<int>> deferred;\n')
at='        while(m.used<final_limit&&!active.empty()){\n'
sub(at,at+(p/'defer_planner.inc').read_text())
# Preserve the wall budget but protect time to use the postponed questions.
sub('m.stop-std::chrono::milliseconds(3),began+std::chrono::milliseconds(SB_LATE_MS)',
    'm.stop-std::chrono::milliseconds(3+m.anchor_keep),began+std::chrono::milliseconds(SB_LATE_MS)')
sub('m.stop-std::chrono::milliseconds(12),start+std::chrono::milliseconds(45)',
    'm.stop-std::chrono::milliseconds(12+m.anchor_keep),start+std::chrono::milliseconds(45)')
sub('m.stop-std::chrono::milliseconds(9),start+std::chrono::milliseconds(64)',
    'm.stop-std::chrono::milliseconds(9+m.anchor_keep),start+std::chrono::milliseconds(64)')
sub('model.cost,witness,model.stop);',
    'model.cost,witness,model.stop-std::chrono::milliseconds(model.anchor_keep));')
sub('    model.budget=strict_q-f.reserve;','    model.budget=strict_q-f.reserve-int(model.deferred.size());')
sub('    model.budget=strict_q;\n    f.core_q=', '    model.budget=strict_q-int(model.deferred.size());\n    f.core_q=')
sub('    anchored045::run(model,group,known,final_particles,done);',
    '    model.budget=strict_q;\n    if(model.deferred.empty())anchored045::run(model,group,known,final_particles,done);\n'
    '    else anchored045::delayed(model,group,known,final_particles,done);')
sub('} // namespace anchored045\n',(p/'defer_run.inc').read_text()+'\n} // namespace anchored045\n')
# Earlier mixed branches are the D2 variants only.
sub('if constexpr(ANCHOR_MODE>=4)if(m.limit<=8', 'if constexpr(4<=ANCHOR_MODE&&ANCHOR_MODE<7)if(m.limit<=8')
for i,name in [(7,'deferred'),(8,'deferred_control')]:
 (p/(name+'.cpp')).write_text(x.replace('#define ANCHOR_MODE 4','#define ANCHOR_MODE '+str(i),1))
