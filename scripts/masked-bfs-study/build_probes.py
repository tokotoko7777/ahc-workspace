#!/usr/bin/env python3
"""Produce frozen offline old/new probes without touching either protected solver."""
import argparse
from pathlib import Path

def once(s, a, b):
    if s.count(a)!=1:
        raise ValueError(f"expected exactly one {a!r}, found {s.count(a)}")
    return s.replace(a,b,1)

def old54(s, log):
    s=once(s,'epoch<(AHC054_SPURS==1?60:30)','epoch<1')
    s=once(s,'    bfs.run(adj,goal,[&](int v){return empty[v];});',
              "    masked_tape::capture('D',0,adj,goal,[&](int v){return empty[v];});\n"
              "    bfs.run(adj,goal,[&](int v){return empty[v];});")
    s=once(s,'        bfs.run(adj,target,[&](int v){return permitted[v];});',
              "        masked_tape::capture('D',0,adj,target,[&](int v){return permitted[v];});\n"
              "        bfs.run(adj,target,[&](int v){return permitted[v];});")
    return '#pragma GCC optimize("O3")\n'+log+'\n#define main old_main_unused\n'+s+'''
#undef main
int main(){
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    Problem p;p.read();
    const auto path=p.trail(Clock::time_point::max());
    for(int v:path)std::cout<<v<<' ';
    std::cout<<'\\n';
}
'''

def install54(s, header):
    a=s.index('#ifndef AHC_MASKED_BFS_WORKSPACE_HPP')
    b=s.index('\n#endif',a)+len('\n#endif')
    assert 'class MaskedBfsWorkspace {' in s[a:b]
    return s[:a]+header+'\n'+s[b:]

EMIT_METHOD= r'''
    // Only inside the research adapter. This BFS owns its result per mode,
    // rather than allocating a Walk each time.
    void flood_into(std::span<const unsigned char> permit, MaskedBfsWorkspace& ws, int mode) const {
        assert(permit.size()==ports_.size());
        auto pass=[&](int x){return node_port_[x]<0||permit[node_port_[x]];};
        const int src=node_[source_];
        if(src<0)return;
        masked_tape::capture('R',mode,q_,src,pass);
        ws.flood(q_,src,pass);
    }
    bool reachable_from(const MaskedBfsWorkspace& ws,int v)const{
        assert(v>=0&&v<int(node_.size()));
        const int x=node_[v];
        return node_[source_]>=0&&x>=0&&ws.reachable(x);
    }
    bool endpoint_from(const MaskedBfsWorkspace& ws,int v)const{
        if(reachable_from(ws,v))return true;
        if(!base_[v])return false;
        for(int u:(*graph_)[v])if(reachable_from(ws,u))return true;
        return false;
    }
'''
def old23(s):
    return once(s,'        int src=node_[source_];\n        if(src<0||!pass(src))return out;',
                  "        int src=node_[source_];\n"
                  "        if(src>=0)masked_tape::capture('R',masked_tape::slot,q_,src,pass);\n"
                  "        if(src<0||!pass(src))return out;")

def install23(s):
    marker='    Walk flood(std::span<const unsigned char> permit) const{'
    s=once(s,marker,EMIT_METHOD+'\n'+marker)
    s=once(s,'    std::vector<int> seen,q;\n    int stamp=0;\n    Board(',
              '    std::vector<int> seen,q;\n    int stamp=0;\n    std::array<MaskedBfsWorkspace,5> mode_work;\n    Board(')
    s=once(s,'demand(busy),jobs(2*t),lane(n),has(c.size()),seen(n),q(n){}',
              'demand(busy),jobs(2*t),lane(n),has(c.size()),seen(n),q(n),\n'
              '        mode_work{MaskedBfsWorkspace(n),MaskedBfsWorkspace(n),MaskedBfsWorkspace(n),\n'
              '                  MaskedBfsWorkspace(n),MaskedBfsWorkspace(n)}{}')
    s=once(s,'    std::array<std::optional<ahc::PhaseBoundaryQuotient::Walk>,5> memo;',
              '    std::array<bool,5> memo{};\n    auto& work=b.mode_work;')
    s=once(s,'                memo[m]=graph->flood(open);++stat.modeBfs;',
              '                graph->flood_into(open,work[m],m);memo[m]=true;++stat.modeBfs;')
    s=once(s,'            const auto& view=*memo[m];','            const auto& view=work[m];')
    s=once(s,'!view.endpoint(v)','!graph->endpoint_from(view,v)')
    return once(s,'if(view.endpoint(r.lane[j]))','if(graph->endpoint_from(view,r.lane[j]))')

def run():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('source054',type=Path)
    p.add_argument('root023',type=Path)
    p.add_argument('output',type=Path)
    a=p.parse_args()
    here=Path(__file__).resolve().parent
    header=(here.parents[1]/'library/masked-bfs-workspace.hpp').read_text()
    log=(here/'masked-tape-capture.inc').read_text()
    raw54=a.source054.read_text()
    src23=a.root023/'src'
    raw23=(src23/'engine-libquotient.cpp').read_text()
    old_adapter=(src23/'tape_libquotient.cpp').read_text()
    tail=once(old_adapter,'#include "engine-libquotient.cpp"', '')
    tail=once(tail,'turn23::Clock::now()+std::chrono::seconds(7)','turn23::Clock::time_point::max()')
    out=a.output
    out.mkdir(parents=True,exist_ok=False)
    (out/'old54.cpp').write_text(old54(raw54,log))
    (out/'stamp54.cpp').write_text(old54(install54(raw54,header),log))
    live=once(old23(raw23),'                memo[m]=graph->flood(open);++stat.modeBfs;',
              '                masked_tape::slot=m;memo[m]=graph->flood(open);++stat.modeBfs;')
    prefix='#pragma GCC optimize("O3")\n#define AHC023_GATE_TEST_ONLY\n'+log+'\n'
    (out/'old23.cpp').write_text(prefix+live+'\n'+tail)
    (out/'stamp23.cpp').write_text(prefix+header+'\n'+install23(raw23)+'\n'+tail)
if __name__=='__main__':run()
