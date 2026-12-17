from pathlib import Path
WD=Path(__file__).resolve().parent
for arm in ('timed_opt','timed_shadow'):
    s=(WD/f'columns_fast_{arm}.cpp').read_text()
    def sub(a,b):
        global s
        assert s.count(a)==1,a
        s=s.replace(a,b)
    s='#ifndef A23_ROOM_LATE_MS\n#define A23_ROOM_LATE_MS 80\n#endif\n'+s
    sub('namespace gate_lns {',preamble:='''namespace room_stock023 {
static void room_run(int,int,int,const std::vector<Crop>&,
                     const std::vector<int>&,const std::vector<std::vector<int>>&,
                     const std::vector<int>&,const std::vector<std::vector<int>>&,
                     std::vector<Task>&,std::chrono::steady_clock::time_point);
}

namespace gate_lns {''')
    sub('    const auto treeStop=stop-chrono::milliseconds(GRAPH_MS);',
        '    const auto nominalTreeStop=stop-chrono::milliseconds(GRAPH_MS);\n'
        '    const auto treeStop=nominalTreeStop-chrono::milliseconds(A23_ROOM_LATE_MS);')
    sub('    plan.diag.raw=plan.total();\n#ifdef AHC023_GATE_DIAGNOSTICS',
        '''    plan.diag.raw=plan.total();
    if constexpr(A23_ROOM_LATE_MS>0) {
        room_stock023::room_run(root,4,t,crop,parent,child,order,adj,candidate,
                               nominalTreeStop+chrono::milliseconds(800));
        int area=0;
        for(auto a:candidate)area+=crop[a.crop].end-crop[a.crop].start+1;
        assert(area>=plan.diag.raw);
        plan.diag.raw=area;
    }
#ifdef AHC023_GATE_DIAGNOSTICS''')
    sub('    if constexpr(ROOM_STOCK_MODE>0)\n      room_stock023::room_run(root,4,t,crops,parent,children,order,adj,result,stop);\n','')
    with (WD/f'columns_late_{arm}.cpp').open('x') as f:f.write(s)
