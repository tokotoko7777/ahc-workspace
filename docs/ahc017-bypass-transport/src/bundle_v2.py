from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-restarts.cpp').read_text()
s=s.replace('struct Edge { int a,b,w; };',(p/'bypass_core.inc').read_text()+'\nstruct Edge { int a,b,w; };',1)
n='            for(int v=edge.b;v!=edge.a&&parent[v]>=0;) {'
assert s.count(n)==1
s=s.replace(n,'            if constexpr(AHC017_BYPASS_ARM) bypass17::record(*this,id,traffic[id],distance,parent);\n'+n,1)
n='#ifndef AHC017_NO_MAIN\nint main()'
assert s.count(n)==1
s=s.replace(n,(p/'bypass_build.inc').read_text()+(p/'batch_match_v2.inc').read_text()+n,1)
n='    std::vector<int> res=start;\n    SearchStats stats;'
assert s.count(n)==1
s=s.replace(n,'''    if constexpr(AHC017_BYPASS_ARM)if(connected){
        Graph g(r); const auto roots=sparse17::balanced(xy);
        const auto until=begin+std::chrono::milliseconds(AHC017_BUILD_ONLY?2890:1480);
        if constexpr(AHC017_BYPASS_ARM<6)start=bypass17::wrapper(r,g,roots,start,until);
        else{
            start=batch17::wrapper(r,g,roots,start,until);
            batch17::print();
        }
        bypass17::print();
    }
'''+n,1)
(p/'engine-repriced.cpp').write_text(s)
