#ifndef AHC017_DST_BOUND
#define AHC017_DST_BOUND 0
#endif
#ifndef AHC017_DST_LATE
#define AHC017_DST_LATE 0
#endif
namespace dstbound17 {
// Closing one edge does not shorten old distances. For its old shortest-path
// tree child v, the final incoming edge into v must differ from the one being
// closed. Thus min(d_old[u]+w(u,v))-d_old[v] over remaining open incident edges
// is a safe nonnegative lower bound for v alone. It says nothing about the
// child's full subtree; only count once per weighted representative root.
I64 bound(const Graph& g,const Sites& roots,const std::vector<Tree>& t,const std::vector<int>& x,
          int day,int id){
    const auto e=g.e[id];const int n=roots.count;
    const auto* trees=t.data()+day*n;
    I64 ret=0;
    for(int i=0;i<n;++i){
        const auto& tree=trees[i];
        const int v=tree.parent[e.a]==id?e.a:tree.parent[e.b]==id?e.b:-1;
        if(v<0)continue;
        int alt=INF_D;
        for(int j=g.off[v];j<g.off[v+1];++j){
            const auto ar=g.adj[j];
            if(ar.id!=id&&x[ar.id]!=day)
                alt=std::min(alt,tree.dist[ar.to]+ar.w);
        }
        assert(alt>=tree.dist[v]);
        ret+=I64(roots.weight[i])*(alt-tree.dist[v]);
    }
    return ret;
}
}
