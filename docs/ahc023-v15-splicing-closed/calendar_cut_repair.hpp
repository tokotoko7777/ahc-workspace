#pragma once
// https://github.com/tokotoko7777/ahc-workspace
#include <array>
#include <bitset>
#include <cassert>

namespace calendar_cut_repair {
template<int N>
struct Repair {
    using Set=std::bitset<N>;
    struct Result{bool feasible=false;int bridges=0,added=0,visits=0;};
    template<class Graph>
    static Set reachable(const Graph& graph,const Set& open,int root) {
        assert(open[root]);
        int q[N],len=1;q[0]=root;
        Set reached;reached[root]=true;
        for(int i=0;i<len;++i)for(int v:graph[q[i]])if(open[v]&&!reached[v]){
            reached[v]=true;q[len++]=v;
        }
        return reached;
    }

    // Add a shortest new-open-cell path from the current reached set to
    // one detached wanted component. Repair is greedy, not a claim of
    // minimum Steiner tree; every accepted output is exactly connected.
    // The input availability is a verified connected superset.
    template<class Graph>
    static Result patch(const Graph& graph,Set& wanted,const Set& allowed,int root,int cap){
        assert((wanted&allowed)==wanted&&wanted[root]&&cap>=0);
        Result info;
        auto reached=reachable(graph,wanted,root);
        while(reached!=wanted){
            Set seen=reached;
            int q[N],len=0,par[N],found=-1;
            for(size_t v=reached._Find_first();v<N;v=reached._Find_next(v)){
                q[len++]=int(v);par[v]=-1;
            }
            for(int i=0;i<len&&found<0;++i){
                const int u=q[i];++info.visits;
                for(int v:graph[u])if(allowed[v]&&!seen[v]){
                    seen[v]=true;par[v]=u;q[len++]=v;
                    if(wanted[v]){found=v;break;}
                }
            }
            if(found<0)return info;
            ++info.bridges;
            for(int u=par[found];!reached[u];u=par[u]){
                assert(!wanted[u]);wanted[u]=true;
                if(++info.added>cap)return info;
            }
            reached=reachable(graph,wanted,root);
        }
        info.feasible=true;return info;
    }
};
} // namespace calendar_cut_repair
