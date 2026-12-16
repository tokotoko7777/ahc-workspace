namespace barrier21 {
struct Count{int visited=0,infeasible=0,queried=0,offered=0,used_full=0;} count;
bundle17::Set suggest(asym21::Holes& dual,const Graph& g,const Sites& site,Distances& sys,
        const std::vector<Tree>& cache,std::vector<::Patch>& ordinary,
        const bundle17::Bucket& bucket,const std::vector<int>& load,int capacity,
        std::vector<int>& x,const Proposal& seed,SearchRng& random,bool full,UpdateStats& stats,TP stop){
    if(!seed.swap||load[seed.db]>=capacity||bucket.lists[seed.da].size()<2)return {};
    ++count.visited;
    const int da=seed.da,db=seed.db,n=site.count,a=seed.a,y=seed.b;
    if(!dual.faces.empty()){
        const auto [p,q]=dual.faces[a];
        if(dual.path(x,db,p,q,-1,y,-1,nullptr)){++count.infeasible;return {};}
        const auto [s,t]=dual.faces[y];
        if(dual.path(x,da,s,t,-1,a,-1,nullptr)){++count.infeasible;return {};}
    }
    const int sample=AHC017_B21==5?std::min(n,5):0;
    int take=-1;I64 best=std::numeric_limits<I64>::min();
    std::array<int,8> ids{};
    std::array<::Patch,10> temp;
    apply_move(x,seed);
    for(int i=0;i<sample;++i){
        const int s=i*n/std::max(1,sample);ids[i]=s;
        if(full)continue;
        sparse17::ledger(sys,cache[da*n+s],da,a,y,temp[2*i],stats);
        sparse17::ledger(sys,cache[db*n+s],db,y,a,temp[2*i+1],stats);
        count.queried+=2;
        if(!temp[2*i].connected||!temp[2*i+1].connected){undo_move(x,seed);return {};}
    }
    count.used_full+=sample>0&&full;
    const auto& pool=bucket.lists[da];
    const int off=random.next()%pool.size();
    for(int j=0;j<std::min(int(pool.size()),12);++j){
        if(!AHC017_FIXED_PROPOSALS&&SearchClock::now()>=stop)break;
        const int c=pool[(off+j)%pool.size()];
        if(c==a||x[c]!=da)continue;
        if(!dual.faces.empty()){
            const auto [u,v]=dual.faces[c];
            if(dual.path(x,db,u,v,-1,-1,-1,nullptr))continue;
        }
        const Edge z=g.e[c];I64 open=0,danger=0;
        for(int i=0;i<sample;++i){
            const int s=ids[i];const auto& from=cache[da*n+s];const auto& to=cache[db*n+s];
            const auto& A=full?ordinary[2*s]:temp[2*i];
            const auto& B=full?ordinary[2*s+1]:temp[2*i+1];
            const int u=bundle17::view_dist(from,A,z.a),v=bundle17::view_dist(from,A,z.b);
            const int bound=std::abs(u-v)-z.w;
            if(bound>0){
                const int node=u>v?z.a:z.b;
                open+=I64(site.weight[s])*bound*std::max(1,from.tout[node]-from.tin[node]);
            }
            const int i0=bundle17::view_edge(to,B,z.a),i1=bundle17::view_edge(to,B,z.b);
            if(i0==c||i1==c){
                const int node=i0==c?z.a:z.b;
                danger+=I64(site.weight[s])*std::max(1,to.tout[node]-to.tin[node]);
            }
        }
        I64 value=open-6500*danger;
        if(value>best){best=value;take=c;}
        if(AHC017_B21==6)break;
    }
    undo_move(x,seed);
    if(take<0)return {};
    ++count.offered;
    bundle17::Set answer;
    answer.add(a,da,db);
    answer.add(take,da,db);
    answer.add(y,db,da);
    return answer;
}
}
