static std::vector<unsigned char> terminal_mst_cut(Model& m,std::vector<std::vector<int>>& group,std::vector<Edges>& known,const std::vector<unsigned char>& exclude={}) {
    using Clock=certified_mst::Clock;
    const auto start=Clock::now();
    const int prefix=m.used;
    auto options=[](int n,int na,const std::vector<std::pair<int,int>>& t){
        if constexpr(D2_CUT_FAST)return ahc045_treecut_flat::options(n,na,t);
        else return ahc045_treecut::options(n,na,t);
    };
    std::vector<unsigned char> blocked(m.m),already(m.m);
    const auto stop=std::min(m.stop-std::chrono::milliseconds(10),start+std::chrono::milliseconds(D2_CUT_MS));
    const auto probe_start=stop-std::chrono::milliseconds(2);
    const auto plan_stop=[&]{return !D2_CUT_FIXED&&Clock::now()>=probe_start;};
    const auto apply_stop=[&]{return !D2_CUT_FIXED&&Clock::now()>=stop;};
    int budget=std::min(D2_CUT_CAP,(m.budget-m.used)/(D2_CUT_AFTER==2?1:3));
    if(budget<=0||Clock::now()>=stop)return blocked;
    const int minA=D2_BICUT==3?1:2;
    const int minB=2;
    std::vector<int> pool;
    for(int h=0;h<m.m;++h)if((exclude.empty()||!exclude[h])&&(int)group[h].size()>=std::min(minA,minB)&&(int)group[h].size()<=m.limit-minA)pool.push_back(h);
    using Mask=uint32_t;
    struct Pair {int a,b;float near,value;};
    std::vector<Pair> chosen;
    std::vector<unsigned char> seen(size_t(m.m)*m.m);
    std::vector<std::pair<float,int>> near;
    constexpr int K=6;
    int dead=0,truncated=0;
    // Exact pruning: if all but one crossing edge have lower bound strictly
    // above the largest upper bound of the original forest, Kruskal will have
    // connected each original group before any second crossing can matter.
    std::vector<float> old_hi(m.m,0);
    if constexpr(D2_CUT_GEN>0)for(int a:pool){
        if(group[a].size()==2)old_hi[a]=m.upper[m.edge(group[a][0],group[a][1])];
        for(auto [x,y]:known[a])old_hi[a]=std::max(old_hi[a],m.upper[m.edge(x,y)]);
    }
    for(int a:pool){
        if(plan_stop())break;
        if((int)group[a].size()<minA||(minA==1&&group[a].size()!=1))continue;
        near.clear();
        for(int b:pool)if(a!=b && (int)group[b].size()>=minB && (int)(group[a].size()+group[b].size())<=m.limit){
            float best=1e9;
            const float hi=std::max(old_hi[a],old_hi[b]);
            int through=0;
            for(int x:group[a])for(int y:group[b]){
                int e=m.edge(x,y);
                best=std::min(best,m.cost[e]);
                if constexpr(D2_CUT_GEN>0)through+=m.lower[e]<=hi;
            }
            if constexpr(D2_CUT_GEN>0)if(through<2){++dead;continue;}
            near.emplace_back(best,b);
        }
        const int take=std::min(K,int(near.size()));
        std::partial_sort(near.begin(),near.begin()+take,near.end());
        for(int i=0;i<take;++i){
            auto [v,b]=near[i];
            auto [x,y]=std::minmax(a,b);
            if(!std::exchange(seen[size_t(x)*m.m+y],1))chosen.push_back({a,b,v,0});
        }
    }
    std::vector<std::array<std::pair<int,int>,4>> samples;
    if constexpr(D2_CUT_GEN==2){
        samples.resize(m.n);
        auto hash=[](uint64_t a){
            a=(a^(a>>30))*0xbf58476d1ce4e5b9ULL;
            a=(a^(a>>27))*0x94d049bb133111ebULL;
            return a^(a>>31);
        };
        for(int city=0;city<m.n;++city){
            auto r=m.pos[city];
            for(int k=0;k<4;++k){
                uint64_t h=hash(1ULL+4*city+k);
                samples[city][k]={r.lx+int(h%(r.rx-r.lx+1)),r.ly+int((h>>32)%(r.ry-r.ly+1))};
            }
        }
    }
    auto predicted=[&](Pair& q,int sample){
        const auto &A=group[q.a],&B=group[q.b];
        std::vector<int> ids=A;ids.insert(ids.end(),B.begin(),B.end());
        int na=A.size(),n=ids.size();
        auto length=[&](int x,int y){
            int e=m.edge(x,y);
            if constexpr(D2_CUT_GEN==2)if(sample>=0){
                auto [a,b]=samples[x][sample];auto [c,d]=samples[y][sample];
                const int dx=m.pos[x].x()-m.pos[y].x(),dy=m.pos[x].y()-m.pos[y].y();
                int sx=a-c,sy=b-d;
                float f=float(std::sqrt(double(sx*sx+sy*sy))-.5f-std::sqrt(double(dx*dx+dy*dy)));
                return std::clamp(m.cost[e]+0.8f*f,m.lower[e],m.upper[e]);
            }
            return m.cost[e];
        };
        struct E{int a,b;float w;};
        std::vector<E> es;
        es.reserve(65);
        float base=0,total=0;
        auto old=[&](int g){
            if(group[g].size()==1)return;
            if(group[g].size()==2) {
                int a=std::find(ids.begin(),ids.end(),group[g][0])-ids.begin(),
                    b=std::find(ids.begin(),ids.end(),group[g][1])-ids.begin();
                float w=length(ids[a],ids[b]);base+=w;es.push_back({a,b,w});return;
            }
            assert(known[g].size()+1==group[g].size());
            for(auto [u,v]:known[g]){
                int i=std::find(ids.begin(),ids.end(),u)-ids.begin(),j=std::find(ids.begin(),ids.end(),v)-ids.begin();
                assert(i<n&&j<n);
                float w=length(u,v);base+=w;es.push_back({i,j,w});
            }
        };
        old(q.a);old(q.b);
        for(int a=0;a<na;++a)for(int b=na;b<n;++b)es.push_back({a,b,length(ids[a],ids[b])});
        std::sort(es.begin(),es.end(),[](E x,E y){return std::tuple{x.w,x.a,x.b}<std::tuple{y.w,y.a,y.b};});
        std::array<int,15> parent;std::iota(parent.begin(),parent.end(),0);
        auto find=[&](int a){while(parent[a]!=a)a=parent[a]=parent[parent[a]];return a;};
        std::vector<std::pair<int,int>> T;
        std::vector<float> d;
        for(auto z:es){
            int a=find(z.a),b=find(z.b);
            if(a==b)continue;
            parent[a]=b;T.emplace_back(z.a,z.b);d.push_back(z.w);total+=z.w;
            if(int(T.size())==n-1)break;
        }
        float best=-1;
        for(auto cut:options(n,na,T))best=std::max(best,base-total+d[cut.edge]);
        return best;
    };
    std::vector<Pair> asks;
    int no_forecast=0;
    std::sort(chosen.begin(),chosen.end(),[](Pair a,Pair b){return std::tuple{a.near,a.a,a.b}<std::tuple{b.near,b.a,b.b};});
    for(auto z:chosen){
        if(plan_stop())break;
        if constexpr(D2_CUT_GEN>0)
            if(++truncated>D2_CUT_BOUNDCAP)break;
        float f=predicted(z,-1);
        if constexpr(D2_CUT_GEN==2){
            f=std::max(0.0f,f);
            for(int i=0;i<4;++i)f+=std::max(0.0f,predicted(z,i));
            f*=0.2f;
        }
        if(f<0.01f){++no_forecast;continue;}
        // Score predicted shift, only a guide to which aggregate oracle question to ask.
        z.value=f+0.04f*std::max(0.0f,m.width-z.near);
        asks.push_back(z);
    }
    std::sort(asks.begin(),asks.end(),[](Pair a,Pair b){return std::tuple{-a.value,a.a,a.b}<std::tuple{-b.value,b.a,b.b};});
    const int size=asks.size();
    int q=0,cert=0,empty=0,migrants=0;
    for(auto z:asks){
        if(q>=budget||apply_stop()||m.used>=m.budget)break;
        if(blocked[z.a]||blocked[z.b]||already[z.a]>=2||already[z.b]>=2)continue;
        const auto &A=group[z.a],&B=group[z.b];
        const int na=A.size(),nb=B.size();
        std::vector<int> ids=A;ids.insert(ids.end(),B.begin(),B.end());
        assert(ids.size()<=size_t(m.limit));
        auto T=m.query(ids,false,false);++q;++already[z.a];++already[z.b];
        std::vector<std::pair<int,int>> local;
        for(auto [x,y]:T){
            int u=std::find(ids.begin(),ids.end(),x)-ids.begin();
            int v=std::find(ids.begin(),ids.end(),y)-ids.begin();
            assert(u<(int)ids.size()&&v<(int)ids.size());local.emplace_back(u,v);
        }
        auto opts=options(ids.size(),na,local);
        if(opts.empty()){++empty;continue;}
        // Under a fixed reply, the removed edge is the only cost difference
        // among certified alternatives; its calibrated value is just ordering.
        auto compare=[&](auto o){
            auto [x,y]=T[o.edge];
            return std::tuple{m.cost[m.edge(x,y)],-std::popcount(o.a^((Mask(1)<<na)-1)), -o.edge};
        };
        auto opt=*std::max_element(opts.begin(),opts.end(),[&](auto a,auto b){return compare(a)<compare(b);});
        const auto [x,y]=T[opt.edge];
        const Mask ma=opt.a;
        auto [u,v]=local[opt.edge];
        assert((u<na)!=(v<na));
        std::vector<int> nextA,nextB;
        Edges eA,eB;
        for(int j=0;j<(int)ids.size();++j)((ma>>j&1)?nextA:nextB).push_back(ids[j]);
        assert(int(nextA.size())==na&&int(nextB.size())==nb);
        for(int j=0;j<(int)T.size();++j)if(j!=opt.edge){
            auto [r,s]=local[j];
            assert((ma>>r&1)==(ma>>s&1));
            ((ma>>r&1)?eA:eB).push_back(T[j]);
        }
        assert(eA.size()+1==nextA.size()&&eB.size()+1==nextB.size());
        ++cert;migrants+=std::popcount(ma^((Mask(1)<<na)-1));
        // Lock both targets in the active and shadow arms. The former commits
        // both memberships after their one certified response; the latter does neither.
        blocked[z.a]=blocked[z.b]=1;
        if constexpr(D2_BICUT==1||D2_BICUT==3){
#if defined(AHC045_DIAGNOSTIC) || defined(AHC045_LATE_AUDIT)
            std::cerr<<"D2SPLIT "<<z.a<<' '<<z.b<<' '<<m.used<<' '<<x<<' '<<y<<' '<<na;
            for(int k:A)std::cerr<<' '<<k;std::cerr<<'\n';
#endif
            group[z.a]=std::move(nextA);group[z.b]=std::move(nextB);
            known[z.a]=std::move(eA);known[z.b]=std::move(eB);
        }
    }
#if defined(AHC045_DIAGNOSTIC) || defined(AHC045_LATE_AUDIT)
    std::cerr<<"D2CUTPREFIX "<<prefix<<'\n';
    std::cerr<<"D2CUTWORK "<<dead<<' '<<truncated<<' '<<budget<<'\n';
    std::cerr<<"D2CUT "<<pool.size()<<' '<<chosen.size()<<' '<<no_forecast<<' '<<size<<' '
             <<q<<' '<<cert<<' '<<empty<<' '<<migrants<<' '
             <<std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count()<<'\n';
#endif
    return blocked;
}
