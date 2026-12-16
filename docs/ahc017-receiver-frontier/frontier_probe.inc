#ifndef AHC017_FRONTIER
#define AHC017_FRONTIER 1
#endif
namespace frontieraudit17 {
struct Profile {
    int calls=0,rows=0,exact=0,roots=0,zero_roots=0,zero=0,loops=0,
        blocked=0,oracle_checks=0,approx_less=0,affected_days=0,
        same_rootcalls=0,root_order_skips=0,leaf_bounds=0;
    I64 accumulated=0;
} prof;
struct Outcome{I64 cost;int roots=0;};

template<class Score>
Outcome compute(const Roads& r,const Sites& s,const Graph& g,const std::vector<Tree>& trees,
        const std::vector<int>& x,const std::vector<int>& load,const int* edges,int n,int from,
        I64 stop_cost,Score&& score,int variant) {
    constexpr I64 bad=recvupper17::bad;
    I64 value[32][8]{},hint[32][8]{},endcost[32][8][20]{};
    bool done[32][8]{};
    unsigned changed[32][8]{};
    const unsigned menu=(1u<<n)-1;
    auto& c=prof;
    ++c.calls;
    for(int d=0;d<r.d;++d) {
        const int room=r.k-load[d];
        unsigned support[3]{};
        done[d][0]=true;
        for(int b=1;b<=int(menu);++b)
            if(d==from||room<__builtin_popcount(static_cast<unsigned>(b)))
                value[d][b]=bad,done[d][b]=true;
        if(room<=0||d==from)continue;
        ++c.affected_days;
        for(int j=0;j<s.count;++j){
            const auto& t=trees[d*s.count+j];
            int child[3]{-1,-1,-1};
            I64 subsize[3]{};
            unsigned affected=0;
            for(int k=0;k<n;++k){
                const auto e=g.e[edges[k]];
                int v=t.parent[e.a]==edges[k]?e.a:t.parent[e.b]==edges[k]?e.b:-1;
                child[k]=v;
                if(v>=0){
                    affected|=1u<<k;support[k]|=1u<<j;
                    subsize[k]=t.tout[v]-t.tin[v];
                }
            }
            if(!affected)continue;
            // Each distinct chosen-tree child represents one distinct
            // destination term of this root, hence no double counting.
            for(unsigned b=1;b<=menu;++b)if(!done[d][b]){
                I64 root_floor=0,root_hint=0;
                if(!(b&affected))continue;
                for(unsigned z=b&affected;z;z&=z-1){
                    const int k=__builtin_ctz(z),v=child[k];
                    root_hint+=subsize[k]*s.weight[j];
                    if(variant>=2){
                        int best=INF_D;
                        for(int i=g.off[v];i<g.off[v+1];++i){
                            const auto ar=g.adj[i];
                            if(x[ar.id]==d)continue;
                            bool gone=false;
                            for(unsigned q=b;q;q&=q-1)
                                if(ar.id==edges[__builtin_ctz(q)]){gone=true;break;}
                            if(!gone)best=std::min(best,t.dist[ar.to]+ar.w);
                        }
                        if(best>=INF_D){root_floor=bad;break;}
                        assert(best>=t.dist[v]);
                        root_floor+=I64(best-t.dist[v])*s.weight[j];
                    }
                }
                hint[d][b]+=root_hint;
                endcost[d][b][j]=root_floor;
                if(root_floor>=bad){value[d][b]=bad;done[d][b]=true;++c.blocked;}
                else value[d][b]=std::min(bad,value[d][b]+root_floor);
                c.leaf_bounds+=root_floor>0;
            }
        }
        for(unsigned b=1;b<=menu;++b)if(!done[d][b]){
            unsigned roots=0;
            for(unsigned z=b;z;z&=z-1)roots|=support[__builtin_ctz(z)];
            changed[d][b]=roots;
            if(!roots){done[d][b]=true; ++c.zero;}
            else ++c.rows;
        }
    }
    Outcome answer{stop_cost,0};
    for(;;){
        ++c.loops;
        const auto lower=day_partition::minimum(value,static_cast<unsigned>(r.d),menu,bad);
        if(lower.cost>=stop_cost)break;
        int d=-1,b=-1;I64 priority=-1;
        for(int i=0;i<r.d;++i){
            const int j=lower.assigned[i];
            if(!j||done[i][j])continue;
            // A witness-heavy row is likely to invalidate an overly optimistic bound.
            const I64 rank=variant==1?hint[i][j]:hint[i][j]+value[i][j];
            if(rank>priority){priority=rank;d=i;b=j;}
        }
        if(d<0){answer.cost=lower.cost;break;}
        I64 threshold=stop_cost;
        if(variant>=3){
            const auto other=day_partition::minimum(value,static_cast<unsigned>(r.d),menu^b,bad,d);
            if(other.cost>=stop_cost){done[d][b]=true;value[d][b]=bad;++c.root_order_skips;continue;}
            threshold=stop_cost-other.cost;
        }
        ++c.exact;
        const auto y=score(d,b,changed[d][b],endcost[d][b],threshold,&answer.roots);
        assert(y>=value[d][b]);
        done[d][b]=true;value[d][b]=y;
        // Monotonicity only for true evaluations or partial bounds
        // that were taken against the global stop cost (not a conditioned cut).
        if(y<bad||variant<3)for(unsigned j=1;j<=menu;++j)
            if((j&b)==unsigned(b)&&!done[d][j])value[d][j]=std::max(value[d][j],y);
    }
    c.roots+=answer.roots;return answer;
}
}
