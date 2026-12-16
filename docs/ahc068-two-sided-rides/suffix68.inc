struct ScheduleTape {
    vector<int> order,cut;
    array<int,V> parent{};
    vector<Op> route;
    int root=-1;
};
namespace suffix68 {
struct SearchStats {int generations=0,attempt=0,kept=0,reused=0,loaded_ops=0,changed=0,full=0,retied=0;};
bool rearrange(ScheduleTape& o,Random& rng,const Problem& p,int steps){
    array<int,V> rank{};for(int i=0;i<V;++i)rank[o.order[i]]=i;
    bool any=false;
    for(int j=0;j<steps;++j){
       bool moved=false;
       for(int rep=0;rep<24&&!moved;++rep){
          const int a=rng.next()%(V-1);
          const int span=1+int(rng.next()%((steps>1)?20:9));
          const int b0=a+((rng.next()&1)?span:-span),b=(b0<0?0:b0>=V?V-1:b0);
          if(a==b)continue;
          const int u=o.order[a],v=o.order[b];
          if(AHC068_SUFFIX_STYLE==1&&p.gd[o.root][u]!=p.gd[o.root][v])continue;
          rank[u]=b;rank[v]=a;
          bool valid=true;
          for(int x:{u,v}){
             const int par=o.parent[x];
             if(par>=0&&rank[x]>=rank[par])valid=false;
             for(int z:p.adj[x])if(o.parent[z]==x&&rank[z]>=rank[x])valid=false;
          }
          if(valid){swap(o.order[a],o.order[b]);any=true;moved=true;}
          else {rank[u]=a;rank[v]=b;}
       }
    }
    return any;
}
void search(Problem& p,const Board& initial,Clock::time_point stop,Random& rng,
            vector<Op>& best,Metrics& measures,SearchStats& stats) {
    vector<ScheduleTape> pool;
    int noImprove=0;
    p.novel=true;p.initial=initial;
    const int diversify=AHC068_SUFFIX_STYLE==1?5:7;
    for(int i=0;AHC068_TEST_ROUTES?i<AHC068_TEST_ROUTES:Clock::now()<stop;++i){
        ScheduleTape t;
        bool fresh=pool.empty()||i%diversify==0;
        int pick=-1,cut=0;
        if(!fresh){
            if(pool.size()==1||i%4!=0)pick=0;else pick=rng.next()%pool.size();
            t.order=pool[pick].order;t.parent=pool[pick].parent;t.root=pool[pick].root;
            // Simpler fixed-layer moves versus mixing order across any
            // dependency-safe portion of the spanning tree.
            const int changes=AHC068_SUFFIX_STYLE==1?1:(noImprove>35?3:1+int(rng.next()%2));
            if(!rearrange(t,rng,p,changes))fresh=true;
            if(!fresh){
                const auto& prior=pool[pick];
                while(cut<V&&t.order[cut]==prior.order[cut])++cut;
                if(cut==V)continue;
                ++stats.attempt;stats.changed+=V-cut;
                p.order=t.order;p.tree_parent=t.parent;p.home=t.root;p.adaptive=false;
            }
        }
        if(fresh){
            const int root=i==0?210:rng.next()%V;
            const auto key=rng.next();
            p.make_order(root,i==0?12:key,false);
            t.order=p.order;t.parent=p.tree_parent;t.root=root;
            ++stats.full;
        }
        int from=0;
        const ScheduleTape* seed=nullptr;
        if(!fresh&&AHC068_SUFFIX_REUSE&&cut){
            const auto& base=pool[pick];
            seed=&base;from=cut;
            stats.reused+=cut;stats.loaded_ops+=base.cut[cut];
        }
        ++measures.finishes;
        if(from>0)p.order=t.order;
        t.route=p.solve(true,stop,3,from,seed?&seed->route:nullptr,seed?&seed->cut:nullptr,&t.cut);
        if(t.route.empty())continue;
        static constexpr bool AUDIT=AHC068_SUFFIX_AUDIT;
        if constexpr(AUDIT)if(from){
            vector<int> pure_cut;
            auto pure=p.solve(true,Clock::time_point::max(),3,0,nullptr,nullptr,&pure_cut);
            assert(pure_cut==t.cut&&pure.size()==t.route.size());
            for(size_t j=0;j<pure.size();++j){
               auto x=pure[j],y=t.route[j];assert(x.d==y.d&&x.r==y.r&&x.c==y.c&&x.h==y.h&&x.w==y.w);
            }
            ++stats.retied;
        }
        ++stats.generations;++noImprove;
        if(t.route.size()<best.size()){best=t.route;noImprove=0;}
        // Preserve a genuinely different peel order while continuing the best.
        if(!fresh&&pick>=0){
            if(t.route.size()<pool[pick].route.size()||
                (t.route.size()==pool[pick].route.size()&&(rng.next()%7)==0)){
               pool[pick]=move(t);++stats.kept;
            }
        }else{
            int same=-1;for(int j=0;j<int(pool.size());++j)if(pool[j].root==t.root)same=j;
            if(same>=0){
                if(t.route.size()<pool[same].route.size())pool[same]=move(t);
            }else if(pool.size()<3||t.route.size()<pool.back().route.size()){
               if(pool.size()==3)pool.pop_back();
               pool.push_back(move(t));
            }
        }
        stable_sort(pool.begin(),pool.end(),[](const auto& a,const auto& b){return a.route.size()<b.route.size();});
    }
}
}
