static void ledger(Distances& sys,const Tree& old,int day,int open,int close,::Patch& p,UpdateStats& s) {
    const Graph& g=sys.g;
    ++s.calls;p.changed=false;p.connected=true;p.sum=old.sum;
    int root=-1;
    if(close>=0){
        const auto a=g.e[close];
        if(old.parent[a.a]==close)root=a.a;
        else if(old.parent[a.b]==close)root=a.b;
    }
    if(root<0&&(open<0||std::abs(old.dist[g.e[open].a]-old.dist[g.e[open].b])<=g.e[open].w)){
        ++s.skips;return;
    }
    // Direct indexed arrays make the inner Dijkstra inexpensive. Count
    // changes when a label is updated instead of rescanning all vertices.
    p.changed=true;
    std::copy_n(old.dist,g.n,p.dist);std::copy_n(old.parent,g.n,p.parent);
    auto& heap=sys.heap;heap.reset();
    I64 total=old.sum;
    int unvisited=0;
    auto decrease=[&](int v,int d,int e) {
        const int prev=p.dist[v];
        total+=d-prev;unvisited-=prev==INF_D;
        p.dist[v]=d;p.parent[v]=e;heap.put({d,v});
    };
    if(root>=0){
        ++s.subtrees;
        const int lo=old.tin[root],hi=old.tout[root];
        s.invalid+=hi-lo;unvisited=hi-lo;
        for(int i=lo;i<hi;++i){
            int u=old.order[i];total+=INF_D-p.dist[u];p.dist[u]=INF_D;p.parent[u]=-1;
        }
        for(int i=lo;i<hi;++i){
            int u=old.order[i];int best=INF_D,e=-1;
            for(int j=g.off[u];j<g.off[u+1];++j){
                const auto a=g.adj[j];const int k=old.tin[a.to];
                if(sys.days[a.id]!=day&&(k<lo||k>=hi)&&old.dist[a.to]+a.w<best){
                    best=old.dist[a.to]+a.w;e=a.id;
                }
            }
            if(e>=0)decrease(u,best,e);
        }
    }else ++s.add_only;
    if(open>=0){
        auto e=g.e[open];const int a=p.dist[e.a],b=p.dist[e.b];
        if(a+e.w<b)decrease(e.b,a+e.w,open);
        else if(b+e.w<a)decrease(e.a,b+e.w,open);
    }
    while(heap.size){
        const auto [d,u]=heap.get();
        if(p.dist[u]!=d)continue;
        ++s.pops;
        for(int i=g.off[u];i<g.off[u+1];++i){
            const auto a=g.adj[i];
            if(sys.days[a.id]!=day&&d+a.w<p.dist[a.to])decrease(a.to,d+a.w,a.id);
        }
    }
    p.sum=total;p.connected=unvisited==0;s.unreachable+=!p.connected;
}
